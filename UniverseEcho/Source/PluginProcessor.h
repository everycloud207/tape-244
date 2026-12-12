#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Params.h"
#include "DSP/Engine.h"

class UniverseEchoProcessor : public juce::AudioProcessor
{
public:
    UniverseEchoProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Jones Universe Echo"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }

    int getNumPrograms() override { return (int) getFactoryPresets().size(); }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;

    // For the UI
    std::atomic<float> inputPeak { 0 }, head1Ms { 120 }, tapeSpeed { 0.6f };
    std::atomic<double> tapePosition { 0 };

private:
    void updateParams();
    float p (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    vc::UniverseEchoEngine engine;
    juce::AudioBuffer<float> mono;
    int currentProgram = 0;
    bool wasPowered = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (UniverseEchoProcessor)
};
