#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

VocalChainProcessor::VocalChainProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createParameterLayout())
{
    const char* ids[NumModules] = { PID::preOn, PID::eqOn, PID::fetOn, PID::laOn, PID::dsOn, PID::teOn, PID::plOn };
    for (int m = 0; m < NumModules; ++m)
        onParams[(size_t) m] = apvts.getRawParameterValue (ids[m]);
}

bool VocalChainProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet(), out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    if (in  != juce::AudioChannelSet::mono() && in  != juce::AudioChannelSet::stereo()) return false;
    // mono -> mono, mono -> stereo (for the plate's width) and stereo -> stereo
    return ! (in == juce::AudioChannelSet::stereo() && out == juce::AudioChannelSet::mono());
}

//==============================================================================
void VocalChainProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    preamp.prepare (sr);
    eq.prepare (sr);
    fet.prepare (sr);
    opto.prepare (sr);
    deEsser.prepare (sr);
    echo.prepare (sr);
    plate.prepare (sr);

    work.setSize (2, chunk);
    dry.setSize (2, chunk);

    for (int m = 0; m < NumModules; ++m)
    {
        const bool on = onParams[(size_t) m]->load() > 0.5f;
        fades[(size_t) m].prepare (sr, 0.02, on ? 1.0f : 0.0f);
        active[(size_t) m] = on;
    }
    inGain.prepare (sr, 0.03, juce::Decibels::decibelsToGain (p (PID::inTrim)));
    outGain.prepare (sr, 0.03, juce::Decibels::decibelsToGain (p (PID::outTrim)));
    updateParams();
}

void VocalChainProcessor::updateParams()
{
    auto i = [this] (const char* id) { return juce::roundToInt (p (id)); };

    preamp.setParams (i (PID::preDrive), i (PID::preHpf), p (PID::preOut));

    vc::ProgramEQ::Settings s;
    s.lowFreq = i (PID::eqLowFreq);   s.lowBoost = p (PID::eqLowBoost); s.lowAtten = p (PID::eqLowAtten);
    s.highFreq = i (PID::eqHighFreq); s.bandwidth = p (PID::eqBandwidth); s.highBoost = p (PID::eqHighBoost);
    s.attenFreq = i (PID::eqAttenFreq); s.highAtten = p (PID::eqHighAtten);
    s.dipFreq = i (PID::eqDipFreq);   s.dip = p (PID::eqDip);
    eq.setParams (s);

    fet.setParams (p (PID::fetIn), p (PID::fetOut), p (PID::fetAttack), p (PID::fetRelease), i (PID::fetRatio));
    opto.setParams (p (PID::laPeak), p (PID::laGain), i (PID::laMode) == 1);
    deEsser.setParams (p (PID::dsFreq), p (PID::dsThresh), p (PID::dsRange), i (PID::dsMode) == 1, p (PID::dsListen) > 0.5f);
    echo.setParams (i (PID::teMode), p (PID::teRate), p (PID::teIntensity), p (PID::teVolume),
                    p (PID::teBass), p (PID::teTreble), p (PID::teWow));
    plate.setParams (p (PID::plDecay), p (PID::plPre), p (PID::plLowCut), p (PID::plHighCut), p (PID::plMix) * 0.01f);

    inGain.set (juce::Decibels::decibelsToGain (p (PID::inTrim)));
    outGain.set (juce::Decibels::decibelsToGain (p (PID::outTrim)));
}

/** Runs one module with a short crossfade when it is switched in or out. A module that
    is fully off is skipped, and is cleared when it comes back so no stale echoes or
    reverb tail replay. */
template <typename Fn>
void VocalChainProcessor::runModule (int idx, float* L, float* R, int n, Fn&& process)
{
    auto& fade = fades[(size_t) idx];
    const bool on = onParams[(size_t) idx]->load() > 0.5f;
    fade.set (on ? 1.0f : 0.0f);

    if (! on && ! fade.isRamping() && fade.cur <= 0.0f)
    {
        active[(size_t) idx] = false;
        return;
    }

    if (! active[(size_t) idx])
    {
        active[(size_t) idx] = true;
        switch (idx)
        {
            case Preamp: preamp.reset(); break;
            case EQ:     eq.reset(); break;
            case FET:    fet.reset(); break;
            case Opto:   opto.reset(); break;
            case DeEss:  deEsser.reset(); break;
            case Echo:   echo.reset(); break;
            case Plate:  plate.reset(); break;
            default: break;
        }
    }

    if (! fade.isRamping() && fade.cur >= 1.0f)
    {
        process (L, R, n);
        return;
    }

    auto* dL = dry.getWritePointer (0);
    auto* dR = dry.getWritePointer (1);
    std::copy (L, L + n, dL);
    std::copy (R, R + n, dR);
    process (L, R, n);
    for (int k = 0; k < n; ++k)
    {
        const float a = fade.next();
        L[k] = dL[k] + (L[k] - dL[k]) * a;
        R[k] = dR[k] + (R[k] - dR[k]) * a;
    }
}

void VocalChainProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numIn = getTotalNumInputChannels(), numOut = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();
    if (numIn == 0 || numOut == 0) return;

    updateParams();

    float peakL = 0, peakR = 0, peakIn = 0;

    for (int offset = 0; offset < numSamples; offset += chunk)
    {
        const int n = juce::jmin (chunk, numSamples - offset);
        auto* L = work.getWritePointer (0);
        auto* R = work.getWritePointer (1);
        const auto* in0 = buffer.getReadPointer (0, offset);
        const auto* in1 = buffer.getReadPointer (numIn > 1 ? 1 : 0, offset);

        for (int k = 0; k < n; ++k)
        {
            const float g = inGain.next();
            L[k] = in0[k] * g;
            R[k] = in1[k] * g;
            peakIn = juce::jmax (peakIn, std::abs (L[k]), std::abs (R[k]));
        }

        runModule (Preamp, L, R, n, [this] (float* l, float* r, int m) { preamp.process (l, r, m); });
        runModule (EQ,     L, R, n, [this] (float* l, float* r, int m) { eq.process (l, r, m); });
        runModule (FET,    L, R, n, [this] (float* l, float* r, int m) { fet.process (l, r, m); });
        runModule (Opto,   L, R, n, [this] (float* l, float* r, int m) { opto.process (l, r, m); });
        runModule (DeEss,  L, R, n, [this] (float* l, float* r, int m) { deEsser.process (l, r, m); });
        runModule (Echo,   L, R, n, [this] (float* l, float* r, int m) { echo.process (l, r, m); });
        runModule (Plate,  L, R, n, [this] (float* l, float* r, int m) { plate.process (l, r, m); });

        for (int k = 0; k < n; ++k)
        {
            const float g = outGain.next();
            L[k] *= g; R[k] *= g;
            peakL = juce::jmax (peakL, std::abs (L[k]));
            peakR = juce::jmax (peakR, std::abs (R[k]));
        }

        if (numOut == 1)
        {
            auto* out = buffer.getWritePointer (0, offset);
            for (int k = 0; k < n; ++k) out[k] = 0.5f * (L[k] + R[k]);
        }
        else
        {
            std::copy (L, L + n, buffer.getWritePointer (0, offset));
            std::copy (R, R + n, buffer.getWritePointer (1, offset));
        }
    }

    for (int ch = 2; ch < numOut; ++ch) buffer.clear (ch, 0, numSamples);

    fetGR.store (active[FET] ? fet.meterGR : 0.0f);
    optoGR.store (active[Opto] ? opto.meterGR : 0.0f);
    optoOutDb.store (opto.meterOutDb);
    deEssGR.store (active[DeEss] ? deEsser.meterGR : 0.0f);
    outPeakL.store (juce::jmax (outPeakL.load() * 0.9f, peakL));
    outPeakR.store (juce::jmax (outPeakR.load() * 0.9f, peakR));
    inPeak.store (juce::jmax (inPeak.load() * 0.9f, peakIn));
}

//==============================================================================
int VocalChainProcessor::getNumPrograms() { return (int) getFactoryPresets().size(); }

const juce::String VocalChainProcessor::getProgramName (int index)
{
    const auto& presets = getFactoryPresets();
    return juce::isPositiveAndBelow (index, (int) presets.size()) ? juce::String (presets[(size_t) index].name) : juce::String();
}

void VocalChainProcessor::setCurrentProgram (int index)
{
    const auto& presets = getFactoryPresets();
    if (! juce::isPositiveAndBelow (index, (int) presets.size())) return;
    currentProgram = index;

    // Back to defaults, then apply the preset's settings (trims are left alone)
    for (auto* param : getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param))
            if (ranged->getParameterID() != PID::inTrim && ranged->getParameterID() != PID::outTrim)
                ranged->setValueNotifyingHost (ranged->getDefaultValue());

    for (const auto& [id, value] : presets[(size_t) index].values)
        if (auto* ranged = apvts.getParameter (id))
            ranged->setValueNotifyingHost (ranged->convertTo0to1 (value));
}

void VocalChainProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void VocalChainProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentProgram = tree.getProperty ("program", 0);
            apvts.replaceState (tree);
        }
}

juce::AudioProcessorEditor* VocalChainProcessor::createEditor() { return new VocalChainEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VocalChainProcessor(); }
