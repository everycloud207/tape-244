// Offline sanity checks for the vocal chain DSP (no JUCE needed).
// g++ -O2 -std=c++17 -I../Source VocalChain/Tests/DspTest.cpp -o dsptest && ./dsptest

#include "DSP/Dynamics.h"
#include "DSP/Tone.h"
#include <cstdio>
#include <functional>

using namespace vc;

static const double SR = 48000.0;

static float rmsDb (const std::vector<float>& v, size_t from = 0, size_t to = 0)
{
    if (to == 0) to = v.size();
    double s = 0; for (size_t i = from; i < to; ++i) s += (double) v[i] * v[i];
    return gainToDb ((float) std::sqrt (s / (double) (to - from)));
}
static bool finite (const std::vector<float>& v) { for (float x : v) if (! std::isfinite (x)) return false; return true; }
static float peak (const std::vector<float>& v) { float p = 0; for (float x : v) p = std::max (p, std::abs (x)); return p; }

static std::vector<float> sine (float f, float db, double secs)
{
    std::vector<float> v ((size_t) (SR * secs));
    const float a = dbToGain (db);
    for (size_t i = 0; i < v.size(); ++i) v[i] = a * (float) std::sin (2 * pi * f * (double) i / SR);
    return v;
}

template <typename M>
static void run (M& m, std::vector<float>& L, std::vector<float>& R)
{
    for (size_t o = 0; o < L.size(); o += 256)
    {
        const int n = (int) std::min<size_t> (256, L.size() - o);
        m.process (L.data() + o, R.data() + o, n);
    }
}

static int fails = 0;
static void check (bool ok, const char* what) { std::printf ("%s %s\n", ok ? "  ok  " : "  FAIL", what); if (! ok) ++fails; }

int main()
{
    // ---------------- Preamp
    {
        Preamp73 p; p.prepare (SR); p.setParams (0, 0, 0.0f);
        auto L = sine (1000, -30, 1), R = L; run (p, L, R);
        std::printf ("Preamp  0 dB drive, -30 dB sine -> %.2f dB\n", rmsDb (L, 4800));
        check (std::abs (rmsDb (L, 4800) - (-33.01f)) < 0.5f, "preamp clean at low level ~unity");

        L = sine (12000, -30, 1); R = L; run (p, L, R);
        std::printf ("Preamp clean, 12 kHz -> %+.2f dB\n", rmsDb (L, 4800) + 33.01f);
        check (std::abs (rmsDb (L, 4800) + 33.01f) < 0.5f, "preamp keeps the top end when clean");

        p.setParams (6, 0, -30.0f);
        L = sine (1000, -10, 1); R = L; run (p, L, R);
        std::printf ("Preamp +30 dB drive, -10 dB sine -> %.2f dB (finite %d)\n", rmsDb (L, 4800), finite (L));
        check (finite (L), "preamp heavy drive finite");

        p.setParams (0, 4, 0.0f);
        L = sine (60, -20, 1); R = L; run (p, L, R);
        std::printf ("Preamp HPF 300 Hz, 60 Hz tone -> %.2f dB (in -23 dB)\n", rmsDb (L, 9600));
        check (rmsDb (L, 9600) < -60, "HPF cuts 60 Hz hard at 300 Hz setting");
    }

    // ---------------- Program EQ
    {
        ProgramEQ e; e.prepare (SR);
        ProgramEQ::Settings s; s.highFreq = 4; s.highBoost = 5; s.bandwidth = 5;
        e.setParams (s);
        auto L = sine (10000, -30, 0.5), R = L; run (e, L, R);
        std::printf ("EQ high boost 5 @10k -> %+.2f dB\n", rmsDb (L, 4800) + 33.01f);
        check (std::abs (rmsDb (L, 4800) + 33.01f - 9.0f) < 1.0f, "high boost 5 gives ~+9 dB");
        s = {}; s.dipFreq = 1; s.dip = 6; e.setParams (s);
        L = sine (300, -30, 0.5); R = L; run (e, L, R);
        std::printf ("EQ dip 6 @300 -> %+.2f dB\n", rmsDb (L, 4800) + 33.01f);
        check (rmsDb (L, 4800) + 33.01f < -5.0f, "mid dip cuts");
    }

    // ---------------- FET 76
    {
        FET76 f; f.prepare (SR); f.setParams (20, 0, 4, 5, 0);
        auto L = sine (1000, -12, 1), R = L; run (f, L, R);
        std::printf ("FET in +20, -12 dB sine: GR %.1f dB, out %.2f dB\n", f.meterGR, rmsDb (L, 24000));
        check (f.meterGR > 10 && f.meterGR < 25, "FET compresses (4:1)");
        f.setParams (20, 0, 4, 5, 4);
        L = sine (1000, -12, 1); R = L; run (f, L, R);
        std::printf ("FET all-buttons GR %.1f dB, finite %d\n", f.meterGR, finite (L));
        check (finite (L), "all-buttons finite");
    }

    // ---------------- Opto 2A
    {
        Opto2A o; o.prepare (SR); o.setParams (40, 50, false);
        auto L = sine (1000, -15, 2), R = L; run (o, L, R);
        std::printf ("Opto PR 40, -15 dB sine: GR %.1f dB, out %.2f dB\n", o.meterGR, rmsDb (L, 48000));
        check (o.meterGR > 2 && o.meterGR < 15, "opto compresses moderately");
        // release: two-stage
        L = std::vector<float> (256 * 563, 0.0f); R = L;
        std::vector<float> t1 (256), t2 (256);
        float gr60 = 0, gr1s = 0;
        for (size_t o2 = 0; o2 < L.size(); o2 += 256)
        {
            o.process (L.data() + o2, R.data() + o2, 256);
            if (o2 <= 0.06 * SR && o2 + 256 > 0.06 * SR) gr60 = o.meterGR;
            if (o2 <= 1.0 * SR && o2 + 256 > 1.0 * SR) gr1s = o.meterGR;
        }
        std::printf ("Opto release: GR after 60 ms %.1f, after 1 s %.1f, after 3 s %.2f\n", gr60, gr1s, o.meterGR);
    }

    // ---------------- De-esser
    {
        DeEsser d; d.prepare (SR); d.setParams (6000, -30, 10, false, false);
        auto L = sine (8000, -10, 0.5), R = L; run (d, L, R);
        std::printf ("De-ess 8k loud: GR %.1f, out change %+.2f dB\n", d.meterGR, rmsDb (L, 4800) + 13.01f);
        check (rmsDb (L, 4800) + 13.01f < -6, "de-esser ducks sibilance");
        L = sine (300, -10, 0.5); R = L; run (d, L, R);
        std::printf ("De-ess 300 Hz: out change %+.2f dB\n", rmsDb (L, 4800) + 13.01f);
        check (std::abs (rmsDb (L, 4800) + 13.01f) < 0.5f, "de-esser leaves lows alone");
    }

    // ---------------- Tape echo
    {
        TapeEcho t; t.prepare (SR); t.setParams (0, 6.5f, 3, 6, 0, 0, 0);
        std::vector<float> L ((size_t) SR, 0.0f), R = L;
        for (int i = 0; i < 48; ++i) L[(size_t) i] = R[(size_t) i] = 0.5f * std::sin (pi * i / 48.0); // short click
        run (t, L, R);
        size_t pk = 200; for (size_t i = 200; i < L.size(); ++i) if (std::abs (L[i]) > std::abs (L[pk])) pk = i;
        std::printf ("Echo mode 1 rate 6.5: first repeat at %.1f ms\n", 1000.0 * pk / SR);
        check (pk > 0.07 * SR && pk < 0.12 * SR, "slapback in the ~90 ms range");

        t.setParams (6, 5, 10, 6, 0, 0, 5);
        L = sine (440, -20, 0.2); L.resize ((size_t) SR * 6, 0.0f); R = L;
        run (t, L, R);
        std::printf ("Echo intensity 10 self-osc, peak %.2f finite %d\n", peak (L), finite (L));
        check (finite (L) && peak (L) < 4.0f, "self-oscillation stays bounded");
    }

    // ---------------- Plate
    {
        for (float rt : { 1.5f, 3.5f })
        {
            Plate140 p; p.prepare (SR); p.setParams (rt, 0, 20, 16000, 0.5f);
            std::vector<float> L ((size_t) SR * 8, 0.0f), R = L;
            L[0] = R[0] = 1.0f;
            run (p, L, R);
            // measure decay: energy in 100 ms windows
            const float e0 = rmsDb (L, (size_t) (0.1 * SR), (size_t) (0.2 * SR));
            const float e1 = rmsDb (L, (size_t) (1.1 * SR), (size_t) (1.2 * SR));
            const float slope = (e0 - e1); // dB per second
            std::printf ("Plate decay %.1f s: measured RT60 ~ %.2f s, finite %d, L/R corr diff %d\n",
                         rt, 60.0f / slope, finite (L), L != R);
            check (std::abs (60.0f / slope - rt) / rt < 0.4f, "plate RT60 roughly as set");
        }
    }

    std::printf (fails ? "\n%d FAILED\n" : "\nall passed\n", fails);
    return fails;
}
