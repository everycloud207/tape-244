#include "PluginProcessor.h"
#include "PluginEditor.h"

using Coeffs = juce::dsp::IIR::Coefficients<float>;
using ArrayCoeffs = juce::dsp::IIR::ArrayCoefficients<float>;

//==============================================================================
CassetteProcessor::CassetteProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout CassetteProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    auto dB = [] (const char* id, const char* name, float lo, float hi, float def)
    {
        return std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name,
                                                      NormalisableRange<float> (lo, hi, 0.1f), def,
                                                      AudioParameterFloatAttributes().withLabel ("dB"));
    };
    auto amount = [] (const char* id, const char* name, float def)
    {
        return std::make_unique<AudioParameterFloat> (
            ParameterID { id, 1 }, name, NormalisableRange<float> (0.0f, 1.0f, 0.001f), def,
            AudioParameterFloatAttributes()
                .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100.0f)) + "%"; })
                .withValueFromStringFunction ([] (const String& s) { return s.getFloatValue() / 100.0f; }));
    };

    p.push_back (dB (ParamIDs::input, "Input", -12.0f, 18.0f, 0.0f));
    p.push_back (dB (ParamIDs::low,   "Low",   -12.0f, 12.0f, 0.0f));
    p.push_back (dB (ParamIDs::mid,   "Mid",   -12.0f, 12.0f, 0.0f));

    NormalisableRange<float> freqRange (250.0f, 5000.0f, 1.0f);
    freqRange.setSkewForCentre (1000.0f);
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::midFreq, 1 }, "Mid Freq",
                                                        freqRange, 1000.0f,
                                                        AudioParameterFloatAttributes().withLabel ("Hz")));

    p.push_back (dB (ParamIDs::high, "High", -12.0f, 12.0f, 0.0f));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { ParamIDs::dbx, 1 }, "dbx NR", true));
    p.push_back (amount (ParamIDs::age,     "Tape Age", 0.25f));
    p.push_back (amount (ParamIDs::wow,     "Wow",      0.25f));
    p.push_back (amount (ParamIDs::flutter, "Flutter",  0.20f));
    p.push_back (amount (ParamIDs::hiss,    "Hiss",     0.15f));
    p.push_back (dB (ParamIDs::output, "Output", -18.0f, 12.0f, 0.0f));
    p.push_back (amount (ParamIDs::mix, "Mix", 1.0f));

    return { p.begin(), p.end() };
}

bool CassetteProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return out == layouts.getMainInputChannelSet();
}

//==============================================================================
void CassetteProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;

    auto initFilter = [this] (Filter& f, const auto& arrayCoeffs)
    {
        f.coefficients = new Coeffs (arrayCoeffs);
        f.reset();
    };

    for (int ch = 0; ch < maxChannels; ++ch)
    {
        initFilter (lowShelf[(size_t) ch],  ArrayCoeffs::makeLowShelf  (sr, 100.0, 0.7f, 1.0f));
        initFilter (midPeak[(size_t) ch],   ArrayCoeffs::makePeakFilter (sr, 1000.0, 0.8f, 1.0f));
        initFilter (highShelf[(size_t) ch], ArrayCoeffs::makeHighShelf (sr, 8000.0, 0.7f, 1.0f));

        // dbx II style emphasis: boost highs before the tape, cut them (and the hiss) after
        const float emph = juce::Decibels::decibelsToGain (8.0f);
        initFilter (preEmph[(size_t) ch], ArrayCoeffs::makeHighShelf (sr, 1500.0, 0.7f, emph));
        initFilter (deEmph[(size_t) ch],  ArrayCoeffs::makeHighShelf (sr, 1500.0, 0.7f, 1.0f / emph));

        // Cassette head bump and low-end roll-off
        initFilter (headBump[(size_t) ch], ArrayCoeffs::makePeakFilter (sr, 90.0, 1.2f,
                                                                         juce::Decibels::decibelsToGain (1.5f)));
        initFilter (tapeHP[(size_t) ch],   ArrayCoeffs::makeHighPass (sr, 28.0, 0.7f));
        initFilter (tapeLP1[(size_t) ch],  ArrayCoeffs::makeLowPass (sr, 12000.0, 0.6f));
        initFilter (tapeLP2[(size_t) ch],  ArrayCoeffs::makeLowPass (sr, 16000.0, 0.5f));

        encDetector[(size_t) ch].prepare (sr, 12.0f);
        decDetector[(size_t) ch].prepare (sr, 12.0f);

        wowDelay[(size_t) ch].prepare (sr, 0.012);
        dryDelay[(size_t) ch].prepare (sr, 0.012);
        hissGen[(size_t) ch].prepare (sr, 1234 + ch * 777);
    }

    for (auto* s : { &inputGain, &outputGain, &mixAmount, &wowDepth, &flutterDepth, &hissLevel })
        s->reset (sr, 0.05);

    wowPhase = wowPhase2 = flutterPhase = 0.0;
    driftState = driftTarget = 0.0f;
    driftCounter = 0;

    lastLow = lastMid = lastHigh = -100.0f;
    lastMidFreq = lastAge = -1.0f;
    updateFilters();

    setLatencySamples (juce::roundToInt (baseDelayMs * 0.001 * sr));
}

void CassetteProcessor::updateFilters()
{
    const float low     = apvts.getRawParameterValue (ParamIDs::low)->load();
    const float mid     = apvts.getRawParameterValue (ParamIDs::mid)->load();
    const float midFreq = apvts.getRawParameterValue (ParamIDs::midFreq)->load();
    const float high    = apvts.getRawParameterValue (ParamIDs::high)->load();
    const float age     = apvts.getRawParameterValue (ParamIDs::age)->load();

    const double nyquistSafe = sr * 0.45;
    auto changed = [] (float a, float b) { return std::abs (a - b) > 1.0e-6f; };

    for (int ch = 0; ch < maxChannels; ++ch)
    {
        const auto c = (size_t) ch;

        if (changed (low, lastLow))
            *lowShelf[c].coefficients = ArrayCoeffs::makeLowShelf (sr, 100.0, 0.7f, juce::Decibels::decibelsToGain (low));

        if (changed (mid, lastMid) || changed (midFreq, lastMidFreq))
            *midPeak[c].coefficients = ArrayCoeffs::makePeakFilter (sr, midFreq, 0.8f, juce::Decibels::decibelsToGain (mid));

        if (changed (high, lastHigh))
            *highShelf[c].coefficients = ArrayCoeffs::makeHighShelf (sr, 8000.0, 0.7f, juce::Decibels::decibelsToGain (high));

        if (changed (age, lastAge))
        {
            // Fresh tape keeps its top end (~16k), worn tape dulls down to ~5k
            const double cutoff = juce::jmin (nyquistSafe, 16000.0 * std::pow (5000.0 / 16000.0, (double) age));
            *tapeLP1[c].coefficients = ArrayCoeffs::makeLowPass (sr, cutoff, 0.6f);
            *tapeLP2[c].coefficients = ArrayCoeffs::makeLowPass (sr, juce::jmin (nyquistSafe, cutoff * 2.0), 0.5f);
        }
    }

    lastLow = low; lastMid = mid; lastMidFreq = midFreq; lastHigh = high; lastAge = age;
}

//==============================================================================
void CassetteProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numCh = juce::jmin (buffer.getNumChannels(), maxChannels);
    const int numSamples = buffer.getNumSamples();

    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);

    updateFilters();

    auto param = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };

    const bool dbxOn = param (ParamIDs::dbx) > 0.5f;
    inputGain.setTargetValue  (juce::Decibels::decibelsToGain (param (ParamIDs::input)));
    outputGain.setTargetValue (juce::Decibels::decibelsToGain (param (ParamIDs::output)));
    mixAmount.setTargetValue  (param (ParamIDs::mix));
    wowDepth.setTargetValue     (std::pow (param (ParamIDs::wow), 1.5f));
    flutterDepth.setTargetValue (std::pow (param (ParamIDs::flutter), 1.5f));
    hissLevel.setTargetValue    (0.012f * param (ParamIDs::hiss));

    const float samplesPerMs = (float) (sr * 0.001);
    const float baseDelay = baseDelayMs * samplesPerMs;
    const double twoPi = juce::MathConstants<double>::twoPi;
    const double wowInc  = twoPi * 0.55 / sr;
    const double wow2Inc = twoPi * 0.23 / sr;
    const double flutInc = twoPi * 7.0  / sr;
    const int driftPeriod = juce::jmax (1, (int) (sr * 0.4));
    const float driftSmooth = (float) std::exp (-1.0 / (sr * 0.3));

    float* channels[maxChannels] = {};
    for (int ch = 0; ch < numCh; ++ch)
        channels[ch] = buffer.getWritePointer (ch);

    float wobbleForUi = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        // ---- transport speed modulation (shared by both channels) ----
        if (--driftCounter <= 0)
        {
            driftCounter = driftPeriod;
            driftTarget = driftRandom.nextFloat() * 2.0f - 1.0f;
        }
        driftState = driftSmooth * driftState + (1.0f - driftSmooth) * driftTarget;

        const float wowMod = (float) (0.7 * std::sin (wowPhase) + 0.3 * std::sin (wowPhase2)) + 0.4f * driftState;
        const float flutMod = (float) std::sin (flutterPhase);

        wowPhase += wowInc;     if (wowPhase > twoPi)     wowPhase -= twoPi;
        wowPhase2 += wow2Inc;   if (wowPhase2 > twoPi)    wowPhase2 -= twoPi;
        flutterPhase += flutInc; if (flutterPhase > twoPi) flutterPhase -= twoPi;

        const float wd = wowDepth.getNextValue();
        const float fd = flutterDepth.getNextValue();
        const float delay = baseDelay + (wd * 2.0f * wowMod + fd * 0.12f * flutMod) * samplesPerMs;
        wobbleForUi = wd * wowMod;

        const float inG  = inputGain.getNextValue();
        const float outG = outputGain.getNextValue();
        const float mix  = mixAmount.getNextValue();
        const float hissAmt = hissLevel.getNextValue();

        for (int ch = 0; ch < numCh; ++ch)
        {
            const auto c = (size_t) ch;
            const float in = channels[ch][i];
            const float dry = dryDelay[c].process (in, baseDelay);

            // ---- channel strip ----
            float x = in * inG;
            x = lowShelf[c].processSample (x);
            x = midPeak[c].processSample (x);
            x = highShelf[c].processSample (x);

            // ---- dbx encode: emphasis + 2:1 compression ----
            if (dbxOn)
            {
                x = preEmph[c].processSample (x);
                const float level = encDetector[c].process (x);
                x *= juce::jmin (40.0f, std::sqrt (dbxRef / juce::jmax (level, 1.0e-5f)));
            }

            // ---- the tape ----
            x = wowDelay[c].process (x, delay);
            x = tape::tapeSaturate (x);
            x = headBump[c].processSample (x);
            x = tapeHP[c].processSample (x);
            x = tapeLP1[c].processSample (x);
            x = tapeLP2[c].processSample (x);
            x += hissAmt * hissGen[c].next();

            // ---- dbx decode: 1:2 expansion + de-emphasis ----
            if (dbxOn)
            {
                const float level = decDetector[c].process (x);
                x *= juce::jmin (40.0f, level / dbxRef);
                x = deEmph[c].processSample (x);
            }

            x *= outG;
            channels[ch][i] = dry + mix * (x - dry);
        }
    }

    transportWobble.store (wobbleForUi);
}

//==============================================================================
juce::AudioProcessorEditor* CassetteProcessor::createEditor()
{
    return new CassetteEditor (*this);
}

void CassetteProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void CassetteProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CassetteProcessor();
}
