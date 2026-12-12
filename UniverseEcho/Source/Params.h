#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace PID
{
    // Front panel (as on the original)
    inline constexpr const char* input     = "input";
    inline constexpr const char* echoIn    = "echo_normal";
    inline constexpr const char* mode      = "mode";
    inline constexpr const char* rate      = "repeat_rate";
    inline constexpr const char* intensity = "intensity";
    inline constexpr const char* echoVol   = "echo_volume";
    inline constexpr const char* revVol    = "reverb_volume";
    inline constexpr const char* bass      = "bass";
    inline constexpr const char* treble    = "treble";

    // Extras
    inline constexpr const char* tapeAge = "tape_age";
    inline constexpr const char* splice  = "splice";
    inline constexpr const char* dry     = "dry";
    inline constexpr const char* output  = "output";
    inline constexpr const char* power   = "power";
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto dial = [] (const char* id, const char* name, float def)
    {
        return std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (0.0f, 10.0f, 0.01f), def,
            AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1); }));
    };

    layout.add (dial (PID::input, "Input Volume", 5.0f));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { PID::echoIn, 1 }, "Echo/Normal", true,
        AudioParameterBoolAttributes().withStringFromValueFunction ([] (bool b, int) { return b ? String ("Echo") : String ("Normal"); })));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { PID::mode, 1 }, "Mode Selector",
        StringArray { "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12" }, 3));
    layout.add (dial (PID::rate, "Repeat Rate", 5.0f));
    layout.add (dial (PID::intensity, "Intensity", 4.0f));
    layout.add (dial (PID::echoVol, "Echo Volume", 6.0f));
    layout.add (dial (PID::revVol, "Reverb Volume", 3.0f));
    layout.add (dial (PID::bass, "Bass", 5.0f));
    layout.add (dial (PID::treble, "Treble", 5.0f));

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { PID::tapeAge, 1 }, "Tape", StringArray { "New", "Used", "Old" }, 1));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { PID::splice, 1 }, "Splice", true));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { PID::dry, 1 }, "Dry Signal", true));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { PID::output, 1 }, "Output", NormalisableRange<float> (-20.0f, 20.0f, 0.1f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { PID::power, 1 }, "Power", true));
    return layout;
}

struct FactoryPreset
{
    const char* name;
    std::vector<std::pair<const char*, float>> values;
};

inline const std::vector<FactoryPreset>& getFactoryPresets()
{
    // Mode values are indexes: 0 = mode 1 ... 11 = mode 12
    static const std::vector<FactoryPreset> presets
    {
        { "Init", {} },
        { "Slapback",            { { PID::mode, 0 }, { PID::rate, 8 }, { PID::intensity, 1.5f }, { PID::echoVol, 5 }, { PID::treble, 4.5f } } },
        { "Slap + Spring",       { { PID::mode, 4 }, { PID::rate, 7 }, { PID::intensity, 1.5f }, { PID::echoVol, 5 }, { PID::revVol, 3.5f } } },
        { "Dub Delay",           { { PID::mode, 3 }, { PID::rate, 3.5f }, { PID::intensity, 6.2f }, { PID::echoVol, 6.5f }, { PID::bass, 6 }, { PID::treble, 3.5f } } },
        { "Dub Delay + Spring",  { { PID::mode, 8 }, { PID::rate, 3.5f }, { PID::intensity, 5.8f }, { PID::echoVol, 6.5f }, { PID::revVol, 4.5f }, { PID::bass, 6 }, { PID::treble, 3.5f } } },
        { "Space Wash",          { { PID::mode, 10 }, { PID::rate, 4 }, { PID::intensity, 5.5f }, { PID::echoVol, 6 }, { PID::revVol, 6.5f }, { PID::treble, 4 } } },
        { "Runaway",             { { PID::mode, 6 }, { PID::rate, 5 }, { PID::intensity, 8.3f }, { PID::echoVol, 5 }, { PID::revVol, 4 }, { PID::treble, 4 } } },
        { "Spring Only",         { { PID::mode, 11 }, { PID::revVol, 6 } } },
        { "Old Tape Wobble",     { { PID::mode, 5 }, { PID::rate, 4 }, { PID::intensity, 4.5f }, { PID::echoVol, 6 }, { PID::revVol, 3 }, { PID::tapeAge, 2 }, { PID::treble, 4 } } },
        { "Wet Only (aux send)", { { PID::mode, 8 }, { PID::rate, 5 }, { PID::intensity, 4.5f }, { PID::echoVol, 8 }, { PID::revVol, 5 }, { PID::dry, 0 } } },
    };
    return presets;
}
