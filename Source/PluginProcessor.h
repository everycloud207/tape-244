#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "TapeDSP.h"

namespace ParamIDs
{
    inline constexpr auto input    = "input";
    inline constexpr auto low      = "low";
    inline constexpr auto mid      = "mid";
    inline constexpr auto midFreq  = "midFreq";
    inline constexpr auto high     = "high";
    inline constexpr auto dbx      = "dbx";
    inline constexpr auto age      = "age";
    inline constexpr auto wow      = "wow";
    inline constexpr auto flutter  = "flutter";
    inline constexpr auto hiss     = "hiss";
    inline constexpr auto output   = "output";
    inline constexpr auto mix      = "mix";
}

class CassetteProcessor : public juce::AudioProcessor
{
public:
    CassetteProcessor();
    ~CassetteProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.05; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // Read by the editor to spin the reels in time with the wow
    std::atomic<float> transportWobble { 0.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void updateFilters();

    static constexpr int maxChannels = 2;
    static constexpr float baseDelayMs = 4.0f;
    static constexpr float dbxRef = 0.25f;   // reference level (~ -12 dBFS) for the 2:1 compander

    double sr = 44100.0;

    using Filter = juce::dsp::IIR::Filter<float>;
    std::array<Filter, maxChannels> lowShelf, midPeak, highShelf;      // channel EQ
    std::array<Filter, maxChannels> preEmph, deEmph;                   // dbx emphasis
    std::array<Filter, maxChannels> headBump, tapeLP1, tapeLP2, tapeHP; // tape response

    std::array<tape::RmsDetector, maxChannels> encDetector, decDetector;
    std::array<tape::ModDelay, maxChannels> wowDelay, dryDelay;
    std::array<tape::HissGenerator, maxChannels> hissGen;

    juce::SmoothedValue<float> inputGain, outputGain, mixAmount, wowDepth, flutterDepth, hissLevel;

    // LFO phases (shared by both channels - it's one piece of tape)
    double wowPhase = 0.0, wowPhase2 = 0.0, flutterPhase = 0.0;
    float driftState = 0.0f, driftTarget = 0.0f;
    int driftCounter = 0;
    juce::Random driftRandom;

    // Cached parameter values so we only recalc filters when something changes
    float lastLow = -100.f, lastMid = -100.f, lastMidFreq = -1.f, lastHigh = -100.f, lastAge = -1.f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CassetteProcessor)
};
