#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace PID
{
    // Global
    inline constexpr const char* inTrim  = "in_trim";
    inline constexpr const char* outTrim = "out_trim";

    // Module power switches, in signal order
    inline constexpr const char* preOn = "pre_on";
    inline constexpr const char* eqOn  = "eq_on";
    inline constexpr const char* fetOn = "fet_on";
    inline constexpr const char* laOn  = "la_on";
    inline constexpr const char* dsOn  = "ds_on";
    inline constexpr const char* teOn  = "te_on";
    inline constexpr const char* plOn  = "pl_on";

    // Preamp 73
    inline constexpr const char* preDrive = "pre_drive";
    inline constexpr const char* preHpf   = "pre_hpf";
    inline constexpr const char* preOut   = "pre_out";

    // Program EQ
    inline constexpr const char* eqLowFreq   = "eq_lf";
    inline constexpr const char* eqLowBoost  = "eq_lboost";
    inline constexpr const char* eqLowAtten  = "eq_latten";
    inline constexpr const char* eqHighFreq  = "eq_hf";
    inline constexpr const char* eqBandwidth = "eq_bw";
    inline constexpr const char* eqHighBoost = "eq_hboost";
    inline constexpr const char* eqAttenFreq = "eq_hattf";
    inline constexpr const char* eqHighAtten = "eq_hatten";
    inline constexpr const char* eqDipFreq   = "eq_dipf";
    inline constexpr const char* eqDip       = "eq_dip";

    // FET 76
    inline constexpr const char* fetIn      = "fet_in";
    inline constexpr const char* fetOut     = "fet_out";
    inline constexpr const char* fetAttack  = "fet_atk";
    inline constexpr const char* fetRelease = "fet_rel";
    inline constexpr const char* fetRatio   = "fet_ratio";

    // Opto 2A
    inline constexpr const char* laPeak  = "la_pr";
    inline constexpr const char* laGain  = "la_gain";
    inline constexpr const char* laMode  = "la_mode";
    inline constexpr const char* laMeter = "la_meter";

    // De-esser
    inline constexpr const char* dsFreq   = "ds_freq";
    inline constexpr const char* dsThresh = "ds_thr";
    inline constexpr const char* dsRange  = "ds_range";
    inline constexpr const char* dsMode   = "ds_mode";
    inline constexpr const char* dsListen = "ds_listen";

    // Tape echo
    inline constexpr const char* teMode      = "te_mode";
    inline constexpr const char* teRate      = "te_rate";
    inline constexpr const char* teIntensity = "te_int";
    inline constexpr const char* teVolume    = "te_vol";
    inline constexpr const char* teBass      = "te_bass";
    inline constexpr const char* teTreble    = "te_treble";
    inline constexpr const char* teWow       = "te_wow";

    // Plate 140
    inline constexpr const char* plDecay   = "pl_decay";
    inline constexpr const char* plPre     = "pl_pre";
    inline constexpr const char* plLowCut  = "pl_lowcut";
    inline constexpr const char* plHighCut = "pl_hicut";
    inline constexpr const char* plMix     = "pl_mix";
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto floatP = [] (const char* id, const char* name, NormalisableRange<float> r, float def, const char* label = "")
    {
        return std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def,
                                                      AudioParameterFloatAttributes().withLabel (label));
    };
    auto lin = [] (float lo, float hi, float step = 0.01f) { return NormalisableRange<float> (lo, hi, step); };
    auto hz = [] (float lo, float hi, float centre)
    {
        NormalisableRange<float> r (lo, hi, 1.0f);
        r.setSkewForCentre (centre);
        return r;
    };
    auto dial = [&] (const char* id, const char* name, float lo, float hi, float def)   // "0-10" style dials
    {
        return std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, lin (lo, hi, 0.1f), def,
            AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1); }));
    };
    auto choice = [] (const char* id, const char* name, StringArray items, int def)
    {
        return std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, items, def);
    };
    auto onOff = [] (const char* id, const char* name, bool def)
    {
        return std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def);
    };

    // Global
    layout.add (floatP (PID::inTrim,  "Input Trim",  lin (-24, 24, 0.1f), 0, "dB"));
    layout.add (floatP (PID::outTrim, "Output Trim", lin (-24, 12, 0.1f), 0, "dB"));

    // Preamp 73
    {
        auto g = std::make_unique<AudioProcessorParameterGroup> ("pre", "Preamp 73", "|");
        g->addChild (onOff (PID::preOn, "Preamp On", true));
        g->addChild (choice (PID::preDrive, "Preamp Gain", { "0", "+5", "+10", "+15", "+20", "+25", "+30" }, 2));
        g->addChild (choice (PID::preHpf, "Preamp HPF", { "Off", "50", "80", "160", "300" }, 2));
        g->addChild (floatP (PID::preOut, "Preamp Output", lin (-30, 10, 0.1f), -10, "dB"));
        layout.add (std::move (g));
    }

    // Program EQ
    {
        auto g = std::make_unique<AudioProcessorParameterGroup> ("eq", "Program EQ", "|");
        g->addChild (onOff (PID::eqOn, "EQ On", true));
        g->addChild (choice (PID::eqLowFreq, "EQ Low Freq", { "20", "30", "60", "100" }, 2));
        g->addChild (dial (PID::eqLowBoost, "EQ Low Boost", 0, 10, 0));
        g->addChild (dial (PID::eqLowAtten, "EQ Low Atten", 0, 10, 0));
        g->addChild (choice (PID::eqHighFreq, "EQ High Freq", { "3k", "4k", "5k", "8k", "10k", "12k", "16k" }, 4));
        g->addChild (dial (PID::eqBandwidth, "EQ Bandwidth", 0, 10, 5));
        g->addChild (dial (PID::eqHighBoost, "EQ High Boost", 0, 10, 0));
        g->addChild (choice (PID::eqAttenFreq, "EQ Atten Sel", { "5k", "10k", "20k" }, 2));
        g->addChild (dial (PID::eqHighAtten, "EQ High Atten", 0, 10, 0));
        g->addChild (choice (PID::eqDipFreq, "EQ Dip Freq", { "200", "300", "500", "700", "1k", "1.5k", "2k", "3k", "4k", "5k", "7k" }, 1));
        g->addChild (dial (PID::eqDip, "EQ Dip", 0, 10, 0));
        layout.add (std::move (g));
    }

    // FET 76
    {
        auto g = std::make_unique<AudioProcessorParameterGroup> ("fet", "FET 76", "|");
        g->addChild (onOff (PID::fetOn, "FET On", true));
        g->addChild (floatP (PID::fetIn,  "FET Input",  lin (-20, 40, 0.1f), 6, "dB"));
        g->addChild (floatP (PID::fetOut, "FET Output", lin (-30, 20, 0.1f), -3, "dB"));
        g->addChild (dial (PID::fetAttack,  "FET Attack",  1, 7, 3));
        g->addChild (dial (PID::fetRelease, "FET Release", 1, 7, 5));
        g->addChild (choice (PID::fetRatio, "FET Ratio", { "4", "8", "12", "20", "All" }, 0));
        layout.add (std::move (g));
    }

    // Opto 2A
    {
        auto g = std::make_unique<AudioProcessorParameterGroup> ("la", "Opto 2A", "|");
        g->addChild (onOff (PID::laOn, "Opto On", true));
        g->addChild (dial (PID::laPeak, "Opto Peak Reduction", 0, 100, 35));
        g->addChild (dial (PID::laGain, "Opto Gain", 0, 100, 68));
        g->addChild (choice (PID::laMode, "Opto Mode", { "Compress", "Limit" }, 0));
        g->addChild (choice (PID::laMeter, "Opto Meter", { "GR", "+4", "+10" }, 0));
        layout.add (std::move (g));
    }

    // De-esser
    {
        auto g = std::make_unique<AudioProcessorParameterGroup> ("ds", "De-esser", "|");
        g->addChild (onOff (PID::dsOn, "De-esser On", true));
        g->addChild (floatP (PID::dsFreq,   "De-ess Freq",      hz (800, 10000, 4000), 6000, "Hz"));
        g->addChild (floatP (PID::dsThresh, "De-ess Threshold", lin (-50, 0, 0.1f), -30, "dB"));
        g->addChild (floatP (PID::dsRange,  "De-ess Range",     lin (0, 20, 0.1f), 8, "dB"));
        g->addChild (choice (PID::dsMode, "De-ess Mode", { "Split", "Wide" }, 0));
        g->addChild (onOff (PID::dsListen, "De-ess Listen", false));
        layout.add (std::move (g));
    }

    // Tape echo
    {
        auto g = std::make_unique<AudioProcessorParameterGroup> ("te", "Tape Echo", "|");
        g->addChild (onOff (PID::teOn, "Echo On", true));
        g->addChild (choice (PID::teMode, "Echo Mode", { "1", "2", "3", "4", "5", "6", "7" }, 0));
        g->addChild (dial (PID::teRate,      "Echo Repeat Rate", 0, 10, 6.5f));
        g->addChild (dial (PID::teIntensity, "Echo Intensity",   0, 10, 2));
        g->addChild (dial (PID::teVolume,    "Echo Volume",      0, 10, 3));
        g->addChild (floatP (PID::teBass,   "Echo Bass",   lin (-10, 10, 0.1f), 0, "dB"));
        g->addChild (floatP (PID::teTreble, "Echo Treble", lin (-10, 10, 0.1f), -2, "dB"));
        g->addChild (dial (PID::teWow, "Echo Wow & Flutter", 0, 10, 3));
        layout.add (std::move (g));
    }

    // Plate 140
    {
        auto g = std::make_unique<AudioProcessorParameterGroup> ("pl", "Plate 140", "|");
        g->addChild (onOff (PID::plOn, "Plate On", true));
        NormalisableRange<float> decay (0.5f, 6.0f, 0.01f); decay.setSkewForCentre (2.0f);
        g->addChild (floatP (PID::plDecay, "Plate Decay", decay, 2.2f, "s"));
        g->addChild (floatP (PID::plPre, "Plate Pre-delay", lin (0, 200, 1), 20, "ms"));
        g->addChild (floatP (PID::plLowCut,  "Plate Low Cut",  hz (20, 600, 150), 150, "Hz"));
        g->addChild (floatP (PID::plHighCut, "Plate High Cut", hz (2000, 16000, 7000), 9000, "Hz"));
        g->addChild (floatP (PID::plMix, "Plate Mix", lin (0, 100, 0.1f), 20, "%"));
        layout.add (std::move (g));
    }

    return layout;
}
