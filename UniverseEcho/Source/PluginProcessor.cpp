#include "PluginProcessor.h"
#include "PluginEditor.h"

UniverseEchoProcessor::UniverseEchoProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createParameterLayout())
{
}

bool UniverseEchoProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet(), out = layouts.getMainOutputChannelSet();
    auto ok = [] (const juce::AudioChannelSet& s) { return s == juce::AudioChannelSet::mono() || s == juce::AudioChannelSet::stereo(); };
    return ok (in) && ok (out);
}

void UniverseEchoProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    const int block = juce::jmax (64, samplesPerBlock);
    engine.prepare (sampleRate, block);
    mono.setSize (1, block);
    updateParams();
    engine.reset();
}

void UniverseEchoProcessor::updateParams()
{
    vc::UniverseEchoEngine::Settings s;
    s.input = p (PID::input);
    s.echoIn = p (PID::echoIn) > 0.5f;
    s.mode = juce::roundToInt (p (PID::mode));
    s.rate = p (PID::rate);
    s.intensity = p (PID::intensity);
    s.echoVolume = p (PID::echoVol);
    s.reverbVolume = p (PID::revVol);
    s.bass = p (PID::bass);
    s.treble = p (PID::treble);
    s.age = (vc::TapeMachine::Age) juce::jlimit (0, 2, juce::roundToInt (p (PID::tapeAge)));
    s.splice = p (PID::splice) > 0.5f;
    s.dry = p (PID::dry) > 0.5f;
    s.outputDb = p (PID::output);
    engine.setParams (s);
}

void UniverseEchoProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int numIn = getTotalNumInputChannels(), numOut = getTotalNumOutputChannels();
    if (n == 0 || numIn == 0) return;

    // Power off: the unit is out of circuit (straight through) and the tape is cleared,
    // like switching the real one off to stop a runaway.
    const bool powered = p (PID::power) > 0.5f;
    if (! powered)
    {
        wasPowered = false;
        inputPeak.store (0.0f);
        for (int ch = numIn; ch < numOut; ++ch) buffer.copyFrom (ch, 0, buffer, 0, 0, n);
        return;
    }
    if (! wasPowered) { wasPowered = true; updateParams(); engine.reset(); }

    updateParams();

    if (mono.getNumSamples() < n) mono.setSize (1, n, false, false, true);   // host sent a bigger block than promised
    auto* m = mono.getWritePointer (0);

    // The original is mono: stereo inputs are summed
    if (numIn > 1)
        for (int i = 0; i < n; ++i) m[i] = 0.5f * (buffer.getSample (0, i) + buffer.getSample (1, i));
    else
        std::copy (buffer.getReadPointer (0), buffer.getReadPointer (0) + n, m);

    engine.process (m, m, n);

    for (int ch = 0; ch < numOut; ++ch)
        buffer.copyFrom (ch, 0, m, n);

    inputPeak.store (juce::jmax (inputPeak.load() * 0.85f, engine.takeInputPeak()));
    head1Ms.store (engine.tape.head1Ms());
    tapeSpeed.store (engine.tape.speedNorm());
    tapePosition.store (engine.tape.tapePosition());
}

void UniverseEchoProcessor::setCurrentProgram (int index)
{
    const auto& presets = getFactoryPresets();
    if (! juce::isPositiveAndBelow (index, (int) presets.size())) return;
    currentProgram = index;
    for (auto* param : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (param))
            if (r->getParameterID() != PID::output && r->getParameterID() != PID::power)
                r->setValueNotifyingHost (r->getDefaultValue());
    for (const auto& [id, value] : presets[(size_t) index].values)
        if (auto* r = apvts.getParameter (id))
            r->setValueNotifyingHost (r->convertTo0to1 (value));
}

const juce::String UniverseEchoProcessor::getProgramName (int index)
{
    const auto& presets = getFactoryPresets();
    return juce::isPositiveAndBelow (index, (int) presets.size()) ? juce::String (presets[(size_t) index].name) : juce::String();
}

void UniverseEchoProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void UniverseEchoProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentProgram = tree.getProperty ("program", 0);
            apvts.replaceState (tree);
        }
}

juce::AudioProcessorEditor* UniverseEchoProcessor::createEditor() { return new UniverseEchoEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new UniverseEchoProcessor(); }
