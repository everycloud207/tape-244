#pragma once

#include <array>

// Cassette stocks. The machine is aligned for high-bias Type II tape (TDK SA), so
// every other stock is heard "as it would sound on that machine": a tape that wants
// less bias comes out a bit duller, one that wants more comes out brighter and
// distorts sooner. Figures are by-ear estimates of each tape's character, not lab data.
struct TapeStock
{
    const char* name;
    const char* type;
    float sensitivityDb;  // playback level for the same record level (higher = louder tape)
    float molDb;          // maximum output level: how hard you can hit it before it saturates
    float hfCutoffHz;     // high-frequency extension at 3 3/4 ips
    float biasTiltDb;     // + brighter / under-biased, - duller / over-biased on this machine
    float noiseDb;        // hiss relative to 0 VU (before dbx)
    float headBumpDb;     // low-end bump on playback
};

inline const std::array<TapeStock, 9>& getTapeStocks()
{
    static const std::array<TapeStock, 9> stocks {{
        { "TDK SA",               "Type II  /  the reference",     0.0f,  0.0f, 14000.0f,  0.0f, -50.0f, 1.5f },
        { "TDK SA-X",             "Type II  /  premium",           1.5f,  1.5f, 15000.0f,  0.0f, -52.0f, 1.5f },
        { "Maxell UD-XLII",       "Type II  /  warm",              0.5f, -1.5f, 13500.0f, -0.7f, -50.0f, 1.8f },
        { "Maxell XLII-S",        "Type II  /  hot",               1.5f,  0.5f, 14000.0f, -0.5f, -52.0f, 1.8f },
        { "Sony UX-S",            "Type II  /  bright",            0.5f,  0.0f, 14500.0f,  0.8f, -51.0f, 1.3f },
        { "BASF Chrome Extra II", "true CrO2  /  quiet, soft lows",-1.0f, -2.0f, 15000.0f,  1.0f, -54.0f, 1.0f },
        { "Tascam 424 Studio",    "Type II cobalt  /  modern",     4.0f,  3.0f, 14000.0f,  0.0f, -52.0f, 1.5f },
        { "TDK D",                "Type I  /  wrong tape, lo-fi", -2.0f, -1.0f,  8000.0f, -3.0f, -46.0f, 2.2f },
        { "TDK MA",               "Type IV metal  /  under-biased",-3.0f, -4.0f, 16000.0f,  3.0f, -48.0f, 1.0f },
    }};
    return stocks;
}
