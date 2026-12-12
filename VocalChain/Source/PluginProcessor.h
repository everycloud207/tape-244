#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Params.h"
#include "DSP/Dynamics.h"
#include "DSP/Tone.h"

class VocalChainProcessor : public juce::AudioProcessor
{
public:
    VocalChainProcessor();
    ~VocalChainProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Vocal Chain"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // Meters, read by the editor
    std::atomic<float> fetGR { 0 }, optoGR { 0 }, optoOutDb { -100 }, deEssGR { 0 };
    std::atomic<float> outPeakL { 0 }, outPeakR { 0 }, inPeak { 0 };

    enum Module { Preamp, EQ, FET, Opto, DeEss, Echo, Plate, NumModules };

private:
    void updateParams();
    template <typename Fn> void runModule (int idx, float* L, float* R, int n, Fn&& process);

    float p (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    vc::Preamp73 preamp;
    vc::ProgramEQ eq;
    vc::FET76 fet;
    vc::Opto2A opto;
    vc::DeEsser deEsser;
    vc::TapeEcho echo;
    vc::Plate140 plate;

    std::array<vc::Ramp, NumModules> fades;
    std::array<bool, NumModules> active {};
    std::array<std::atomic<float>*, NumModules> onParams {};

    vc::Ramp inGain, outGain;
    juce::AudioBuffer<float> work, dry;
    static constexpr int chunk = 512;
    double sr = 44100.0;
    int currentProgram = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalChainProcessor)
};
