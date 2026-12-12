#pragma once

#include "Params.h"

// Factory presets. Anything not listed stays at its default.
// Choice parameters take the index of the option, switches take 0/1.
struct FactoryPreset
{
    const char* name;
    std::vector<std::pair<const char*, float>> values;
};

inline const std::vector<FactoryPreset>& getFactoryPresets()
{
    static const std::vector<FactoryPreset> presets
    {
        { "Init", {} },

        { "Amy - Back To Black",
          { { PID::preDrive, 3 }, { PID::preHpf, 2 }, { PID::preOut, -14 },
            { PID::eqLowFreq, 3 }, { PID::eqLowBoost, 2 }, { PID::eqLowAtten, 3 },
            { PID::eqHighFreq, 3 }, { PID::eqBandwidth, 6 }, { PID::eqHighBoost, 3 },
            { PID::eqHighAtten, 1 }, { PID::eqDipFreq, 1 }, { PID::eqDip, 3 },
            { PID::fetIn, 10 }, { PID::fetOut, -5 }, { PID::fetAttack, 5 }, { PID::fetRelease, 6 }, { PID::fetRatio, 1 },
            { PID::laPeak, 40 }, { PID::laGain, 72 },
            { PID::dsFreq, 6500 }, { PID::dsThresh, -30 }, { PID::dsRange, 8 },
            { PID::teMode, 0 }, { PID::teRate, 7 }, { PID::teIntensity, 1.5f }, { PID::teVolume, 4.5f },
            { PID::teBass, -2 }, { PID::teTreble, -3 }, { PID::teWow, 3 },
            { PID::plDecay, 1.6f }, { PID::plPre, 15 }, { PID::plLowCut, 220 }, { PID::plHighCut, 7500 }, { PID::plMix, 22 } } },

        { "Amy - Frank",
          { { PID::preDrive, 2 }, { PID::preOut, -10 },
            { PID::eqHighFreq, 4 }, { PID::eqHighBoost, 3 }, { PID::eqDipFreq, 1 }, { PID::eqDip, 2 },
            { PID::fetIn, 8 }, { PID::fetOut, -4 }, { PID::fetAttack, 4 }, { PID::fetRelease, 5 },
            { PID::laPeak, 35 }, { PID::laGain, 70 },
            { PID::teRate, 6 }, { PID::teVolume, 2.5f }, { PID::teIntensity, 1 },
            { PID::plDecay, 1.3f }, { PID::plPre, 10 }, { PID::plMix, 15 } } },

        { "Buckley - Grace",
          { { PID::preDrive, 1 }, { PID::preOut, -5 },
            { PID::eqLowFreq, 2 }, { PID::eqLowBoost, 1 }, { PID::eqLowAtten, 2 },
            { PID::eqHighFreq, 5 }, { PID::eqBandwidth, 7 }, { PID::eqHighBoost, 4 },
            { PID::eqDipFreq, 2 }, { PID::eqDip, 2 },
            { PID::fetIn, 6 }, { PID::fetOut, -3 }, { PID::fetAttack, 3 }, { PID::fetRelease, 5 },
            { PID::laPeak, 45 }, { PID::laGain, 70 },
            { PID::dsFreq, 7000 }, { PID::dsThresh, -32 }, { PID::dsRange, 7 },
            { PID::teMode, 3 }, { PID::teRate, 3.5f }, { PID::teIntensity, 4 }, { PID::teVolume, 3 },
            { PID::teBass, -3 }, { PID::teTreble, -4 }, { PID::teWow, 4 },
            { PID::plDecay, 3.8f }, { PID::plPre, 45 }, { PID::plLowCut, 250 }, { PID::plHighCut, 7000 }, { PID::plMix, 30 } } },

        { "Buckley - Hallelujah",
          { { PID::preDrive, 1 }, { PID::preOut, -5 },
            { PID::eqHighFreq, 5 }, { PID::eqBandwidth, 7 }, { PID::eqHighBoost, 3 },
            { PID::fetIn, 4 }, { PID::fetOut, -2 }, { PID::fetAttack, 2 }, { PID::fetRelease, 4 },
            { PID::laPeak, 40 }, { PID::laGain, 70 },
            { PID::teOn, 0 },
            { PID::plDecay, 2.8f }, { PID::plPre, 35 }, { PID::plHighCut, 8000 }, { PID::plMix, 22 } } },

        { "Stacked Comp (no FX)",
          { { PID::fetIn, 10 }, { PID::fetOut, -5 }, { PID::laPeak, 40 }, { PID::laGain, 72 },
            { PID::teOn, 0 }, { PID::plOn, 0 } } },
    };
    return presets;
}
