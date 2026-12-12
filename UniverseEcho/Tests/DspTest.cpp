// Offline checks for Jones Universe Echo (no JUCE).
// g++ -O2 -std=c++17 -IUniverseEcho/Source UniverseEcho/Tests/DspTest.cpp -o uetest && ./uetest

#include "DSP/Engine.h"
#include <chrono>
#include <cstdio>

using namespace vc;
static const double SR = 48000.0;
static int fails = 0;
static void check (bool ok, const char* what) { std::printf ("%s %s\n", ok ? "  ok  " : "  FAIL", what); if (! ok) ++fails; }

static std::vector<float> runEngine (UniverseEchoEngine& e, std::vector<float> in)
{
    std::vector<float> out (in.size());
    for (size_t o = 0; o < in.size(); o += 256)
    {
        const int n = (int) std::min<size_t> (256, in.size() - o);
        e.process (in.data() + o, out.data() + o, n);
    }
    return out;
}

static std::vector<float> click (double secs)
{
    std::vector<float> v ((size_t) (SR * secs), 0.0f);
    for (int i = 0; i < 24; ++i) v[(size_t) i] = 0.5f * (float) std::sin (pi * i / 24.0);
    return v;
}

static float rmsDb (const std::vector<float>& v, double t0, double t1)
{
    double s = 0; size_t a = (size_t) (t0 * SR), b = std::min (v.size(), (size_t) (t1 * SR));
    for (size_t i = a; i < b; ++i) s += (double) v[i] * v[i];
    return gainToDb ((float) std::sqrt (s / (double) std::max<size_t> (1, b - a)));
}

static double firstEchoMs (const std::vector<float>& v)
{
    // biggest peak after 30 ms, within the first 700 ms
    size_t best = (size_t) (0.03 * SR);
    for (size_t i = best; i < (size_t) (0.7 * SR); ++i) if (std::abs (v[i]) > std::abs (v[best])) best = i;
    return 1000.0 * (double) best / SR;
}

int main()
{
    UniverseEchoEngine::Settings base;
    base.dry = false; base.reverbVolume = 0; base.intensity = 0; base.echoVolume = 8;
    base.age = TapeMachine::Age::New; base.splice = false;

    // ---- head timings vs the measured originals
    const double expect[2][3] = { { 177, 337, 489 }, { 69, 131, 189 } };
    for (int r = 0; r < 2; ++r)
        for (int h = 0; h < 3; ++h)
        {
            UniverseEchoEngine e; e.prepare (SR, 256);
            auto s = base; s.mode = h; s.rate = r == 0 ? 0.0f : 10.0f;
            e.setParams (s); e.reset();
            auto out = runEngine (e, click (1.0));
            const double ms = firstEchoMs (out);
            char buf[128];
            std::snprintf (buf, sizeof buf, "rate %s head %d: %.1f ms (original %.0f ms)", r ? "max" : "min", h + 1, ms, expect[r][h]);
            check (std::abs (ms - expect[r][h]) < expect[r][h] * 0.04, buf);
        }

    // ---- unity through the input amp, dry only
    {
        UniverseEchoEngine e; e.prepare (SR, 256);
        auto s = base; s.dry = true; s.echoVolume = 0; s.mode = 0; e.setParams (s); e.reset();
        std::vector<float> in ((size_t) SR);
        for (size_t i = 0; i < in.size(); ++i) in[i] = 0.05f * (float) std::sin (2 * pi * 440 * i / SR);
        auto out = runEngine (e, in);
        const float diff = rmsDb (out, 0.2, 1.0) - rmsDb (in, 0.2, 1.0);
        std::printf ("dry level change at Input 5: %+.2f dB\n", diff);
        check (std::abs (diff) < 0.5f, "input volume 5 is unity");
        for (size_t i = 0; i < in.size(); ++i) in[i] = 0.05f * (float) std::sin (2 * pi * 12000 * i / SR);
        UniverseEchoEngine e2; e2.prepare (SR, 256); e2.setParams (s); e2.reset();
        auto out2 = runEngine (e2, in);
        const float hf = rmsDb (out2, 0.2, 1.0) - rmsDb (in, 0.2, 1.0);
        std::printf ("dry 12 kHz change: %+.2f dB\n", hf);
        check (std::abs (hf) < 0.5f, "dry path keeps the top end");
    }

    // ---- intensity: decays at 5, self-oscillates at 9.5 (mode 1), mode 11 goes earlier
    auto tail = [&] (int mode, float intensity)
    {
        UniverseEchoEngine e; e.prepare (SR, 256);
        auto s = base; s.mode = mode; s.intensity = intensity; s.rate = 5;
        e.setParams (s); e.reset();
        auto out = runEngine (e, click (8.0));
        bool finite = true; float pk = 0;
        for (float x : out) { if (! std::isfinite (x)) finite = false; pk = std::max (pk, std::abs (x)); }
        const float t = rmsDb (out, 7.0, 8.0);
        std::printf ("mode %d intensity %.1f: level at 7-8 s %.1f dB, peak %.2f, finite %d\n", mode + 1, intensity, t, pk, finite);
        return std::make_pair (t, finite && pk < 4.0f);
    };
    check (tail (0, 5.0f).first < -60.0f, "mode 1 intensity 5 dies away");
    auto osc = tail (0, 9.5f);
    check (osc.first > -30.0f && osc.second, "mode 1 intensity 9.5 self-oscillates, bounded");
    auto m11 = tail (10, 6.5f);
    auto m1  = tail (0, 6.5f);
    check (m11.first > m1.first + 6.0f && m11.second, "more heads run away sooner (mode 11 vs 1 at 6.5)");

    // ---- mode 12: reverb only, no echoes
    {
        UniverseEchoEngine e; e.prepare (SR, 256);
        auto s = base; s.mode = 11; s.reverbVolume = 6; s.echoVolume = 8; s.intensity = 6;
        e.setParams (s); e.reset();
        std::vector<float> burst ((size_t) SR * 4, 0.0f);
        Noise nz; for (size_t i = 0; i < (size_t) (0.1 * SR); ++i) burst[i] = 0.25f * nz.next();
        auto out = runEngine (e, burst);
        std::printf ("mode 12: 0.1-0.5 s %.1f dB, 2.5-3 s %.1f dB\n", rmsDb (out, 0.1, 0.5), rmsDb (out, 2.5, 3.0));
        check (rmsDb (out, 0.1, 0.5) > -40.0f, "spring is there in mode 12");

        // spring decay
        const float a = rmsDb (out, 0.3, 0.5), b = rmsDb (out, 1.3, 1.5);
        std::printf ("spring RT60 ~ %.2f s\n", 60.0f / (a - b));
        check (60.0f / (a - b) > 1.5f && 60.0f / (a - b) < 4.0f, "spring decay in the 2-3 s range");
    }

    // ---- echo/normal: Normal cuts new input but repeats keep going
    {
        UniverseEchoEngine e; e.prepare (SR, 256);
        auto s = base; s.mode = 0; s.intensity = 0; s.echoIn = false;
        e.setParams (s); e.reset();
        auto out = runEngine (e, click (0.6));
        check (rmsDb (out, 0.0, 0.6) < -70.0f, "Normal switch keeps signal off the tape");
    }

    // ---- repeat rate glide: speed change bends pitch of echoes already on tape
    {
        UniverseEchoEngine e; e.prepare (SR, 256);
        auto s = base; s.mode = 2; s.rate = 3; s.intensity = 0;
        e.setParams (s); e.reset();
        std::vector<float> in ((size_t) (SR * 0.4));
        for (size_t i = 0; i < in.size(); ++i) in[i] = 0.2f * (float) std::sin (2 * pi * 1000 * i / SR);
        in.resize ((size_t) SR * 2, 0.0f);
        std::vector<float> out (in.size());
        for (size_t o = 0; o < in.size(); o += 256)
        {
            if (o == (size_t) (0.4 * SR) / 256 * 256) { s.rate = 8; e.setParams (s); }
            e.process (in.data() + o, out.data() + o, 256);
        }
        // count zero crossings in the echo window to estimate pitch
        int zc = 0; size_t a = (size_t) (0.45 * SR), b = (size_t) (0.6 * SR);
        for (size_t i = a + 1; i < b; ++i) if ((out[i - 1] < 0) != (out[i] < 0)) ++zc;
        const double f = zc / 2.0 / ((double) (b - a) / SR);
        std::printf ("1 kHz echo while speeding up plays back at ~%.0f Hz\n", f);
        check (f > 1100, "speeding the motor bends echoes up in pitch");
    }

    // ---- CPU, worst case (mode 11, reverb, old tape)
    {
        UniverseEchoEngine e; e.prepare (SR, 256);
        auto s = base; s.mode = 10; s.reverbVolume = 6; s.intensity = 5; s.age = TapeMachine::Age::Old; s.splice = true;
        e.setParams (s); e.reset();
        auto in = click (10.0);
        auto t0 = std::chrono::steady_clock::now();
        auto out = runEngine (e, in);
        const double secs = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        std::printf ("CPU: %.2f%% of one core\n", 100.0 * secs / 10.0);
    }

    std::printf (fails ? "\n%d FAILED\n" : "\nall passed\n", fails);
    return fails;
}
