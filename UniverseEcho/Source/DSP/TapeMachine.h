#pragma once

// The tape echo section, modelled the way the real machine works:
//
//   input amp -> record amp (pre-emphasis) -> record head (tape saturation, bias hiss)
//   -> tape loop moving at the motor's speed -> 3 playback heads at fixed distances
//   -> playback amp (de-emphasis, head bump, gap loss) -> Intensity back to the record amp
//
// The tape is tracked by *position*, not by a fixed delay time: every sample written
// remembers where on the tape it went. Each playback head reads whatever is passing
// under it now. So when the motor speeds up or slows down (Repeat Rate, wow, flutter,
// the splice going through the capstan), echoes already on the tape bend in pitch
// exactly like the real thing, and each head hears the speed change differently.

#include "Common.h"

namespace vc
{

class TapeMachine
{
public:
    // Head distances from the record head, in units of head 1.
    // Measured head 1 = 69-177 ms, head 2 = 131-337 ms, head 3 = 189-489 ms.
    static constexpr double headDist[3] = { 1.0, 1.90, 2.75 };
    static constexpr double head1Fast = 0.069, head1Slow = 0.177;
    static constexpr double loopLength = 70.0;     // tape loop length, in head-1 distances

    enum class Age { New, Used, Old };

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        const int maxDelay = (int) (sr * head1Slow * headDist[2] * 1.6) + 64;
        size = 1; while (size < maxDelay) size <<= 1;
        mask = size - 1;
        tape.assign ((size_t) size, 0.0f);
        pos.assign ((size_t) size, 0.0);

        preEmph.highShelf (sr, 2500.0, 0.7, 6.0);
        deEmph.highShelf (sr, 2500.0, 0.7, -6.0);
        recHP.set (sr, 40.0);
        playHP.set (sr, 55.0);
        dc.prepare (sr);
        speedC = timeCoef (sr, 0.35);          // capstan motor inertia
        scrapeLP.set (sr, 90.0);
        hissHP.set (sr, 1500.0);

        // Fixed "personality" of this tape loop: stretch along its length and oxide wear.
        Noise n; n.s = 90210;
        for (auto& v : stretch) v = n.next();
        for (int pass = 0; pass < 3; ++pass)                       // smooth it
            for (size_t i = 0; i < stretch.size(); ++i)
                stretch[i] = 0.25f * stretch[(i + stretch.size() - 1) % stretch.size()] + 0.5f * stretch[i]
                           + 0.25f * stretch[(i + 1) % stretch.size()];
        for (auto& v : oxide) v = std::pow (std::abs (n.next()), 8.0f);   // mostly 0, a few bad spots

        lastTone = -1;
        reset();
    }

    void reset()
    {
        std::fill (tape.begin(), tape.end(), 0.0f);
        w = 0;
        speed = targetSpeed;
        w = 0; pNow = (double) size * speed;   // tape as if it had already been running
        for (int i = 0; i < size; ++i) pos[(size_t) i] = pNow - (double) (size - i) * speed;
        for (int h = 0; h < 3; ++h) d[h] = headDist[h] / speed;
        fbState = 0;
        for (auto* f : { &preEmph, &deEmph, &bump, &gapLP1, &gapLP2, &ageLP }) f->reset();
        recHP.reset(); playHP.reset(); scrapeLP.reset(); hissHP.reset();
        capPh = rollPh = 0;
    }

    struct Settings
    {
        int mode = 0;               // 0..11 (front panel 1..12)
        float rate = 5;             // 0..10
        float intensity = 4;        // 0..10
        Age age = Age::Used;
        bool splice = true;
        bool echoIn = true;         // Echo/Normal switch
    };

    void setParams (const Settings& s)
    {
        // Modes 1-4: echo only, 5-11: echo + reverb, 12: reverb only
        static constexpr bool heads[12][3] = {
            { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 }, { 0, 1, 1 },
            { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 }, { 1, 1, 0 }, { 0, 1, 1 }, { 1, 0, 1 }, { 1, 1, 1 },
            { 0, 0, 0 } };
        const int m = std::clamp (s.mode, 0, 11);
        int count = 0;
        for (int h = 0; h < 3; ++h) { headOn[h] = heads[m][h]; count += heads[m][h] ? 1 : 0; }
        // Heads are mixed through a resistor network, so each one is padded down as more join
        headMix = 1.0f / std::pow ((float) std::max (1, count), 0.7f);

        // Repeat Rate turns the motor voltage: tape speed is linear in the knob.
        const double vSlow = 1.0 / (head1Slow * sr), vFast = 1.0 / (head1Fast * sr);
        targetSpeed = vSlow + (vFast - vSlow) * std::clamp (s.rate, 0.0f, 10.0f) / 10.0;

        // Intensity: the playback signal fed back to the record amp. With one head the
        // loop crosses unity at about 8 (more heads = sooner, as on the original).
        fbGain = std::pow (std::clamp (s.intensity, 0.0f, 10.0f) / 10.0f, 1.3f) * 1.38f / playbackLevel;

        age = s.age;
        splice = s.splice;
        echoIn = s.echoIn;
        switch (age)
        {
            case Age::New:  wfDepth = 0.6f; hissLevel = dbToGain (-80.0f); ageCut = 1.00f; wearDepth = 0.15f; break;
            case Age::Used: wfDepth = 1.0f; hissLevel = dbToGain (-72.0f); ageCut = 0.80f; wearDepth = 0.45f; break;
            case Age::Old:  wfDepth = 1.9f; hissLevel = dbToGain (-64.0f); ageCut = 0.58f; wearDepth = 0.85f; break;
        }
    }

    /** Process mono audio. in = input-amp output. echoOut gets the playback signal
        (before the Bass/Treble tone controls). */
    void process (const float* in, float* echoOut, int n)
    {
        const double twoPi = 2 * pi;
        for (int i = 0; i < n; ++i)
        {
            // ---------------- transport
            speed = targetSpeed + speedC * (speed - targetSpeed);
            const double sNorm = speed * sr * head1Fast;          // 1 at the fastest setting, ~0.39 at slowest

            // Speed deviation: capstan eccentricity, pinch roller, tape stretch round the
            // loop, scrape flutter, and the splice thumping through the capstan.
            capPh  += twoPi * 9.5 * sNorm / sr;  if (capPh > twoPi) capPh -= twoPi;
            rollPh += twoPi * 2.7 * sNorm / sr;  if (rollPh > twoPi) rollPh -= twoPi;
            const double loopPhase = std::fmod (pNow, loopLength) / loopLength;
            const float stretchV = lookup (stretch, loopPhase);
            const float scrape = scrapeLP.process (noise.next());
            float dev = wfDepth * (0.0011f * (float) std::sin (capPh) + 0.0007f * (float) std::sin (rollPh)
                                   + 0.0016f * stretchV + 0.0035f * scrape);
            if (splice)
            {
                const double sp = std::fmod (pNow + 0.3, loopLength);   // capstan sits just past the record head
                if (sp < 0.04) dev -= 0.004f * (float) std::sin (pi * sp / 0.04);
            }
            const double v = speed * (1.0 + dev);
            pNow += v;

            // ---------------- playback heads (read before writing this sample)
            float sum = 0;
            for (int h = 0; h < 3; ++h)
            {
                // Find how long ago the tape now under head h passed the record head:
                // p(now) - p(now - d) = distance. One Newton step per sample tracks it.
                const double target = pNow - headDist[h];
                const double pAt = posAt (d[h]);
                const double vAt = std::max (1.0e-9, posAt (d[h] - 1.0) - pAt);
                d[h] = std::clamp (d[h] + (pAt - target) / vAt, 4.0, (double) (size - 8));

                if (! headOn[h]) continue;
                float s = tapeAt (d[h]);

                // Oxide wear and the splice on this stretch of tape
                const double under = std::fmod (target, loopLength);
                const double lp = (under < 0 ? under + loopLength : under) / loopLength;
                float g = 1.0f - wearDepth * lookup (oxide, lp);
                if (splice && under >= 0 && under < 0.05) g *= 0.55f;
                sum += s * g;
            }

            // ---------------- playback amp
            float y = playHP.process (sum * playbackLevel * headMix);
            y = bump.process (y);
            y = gapLP2.process (gapLP1.process (y));
            y = ageLP.process (y);
            y = deEmph.process (y);
            y += hissLevel * hissHP.process (noise.next()) * (headOn[0] + headOn[1] + headOn[2] > 0 ? 1.0f : 0.0f);
            echoOut[i] = y;

            // ---------------- record path
            float rec = (echoIn ? in[i] : 0.0f) + fbState;
            rec = preEmph.process (recHP.process (rec));
            rec = tapeSat (rec);
            rec += hissLevel * 0.5f * noise.next();               // bias noise
            fbState = dc.process (feedbackAmp (y * fbGain));

            tape[(size_t) w] = rec;
            pos[(size_t) w] = pNow;
            w = (w + 1) & mask;
        }
        updateTone();
    }

    /** Current head-1 delay in ms (for display). */
    float head1Ms() const { return (float) (1000.0 * d[0] / sr); }
    double tapePosition() const { return pNow; }
    float speedNorm() const { return (float) (speed * sr * head1Fast); }

private:
    // Tape: soft, symmetric compression with the record pre-emphasis in front of it,
    // so loud highs squash first (the "darker on every repeat" character).
    static float tapeSat (float x)
    {
        const float k = 1.25f;
        return std::tanh (k * x) / k;
    }
    // Playback/feedback amp: transistor stage, a bit asymmetric, clips when pushed.
    static float feedbackAmp (float x)
    {
        x = std::clamp (x, -3.0f, 3.0f);
        return std::tanh (x + 0.08f * x * x) * 0.98f;
    }

    double posAt (double delaySamples) const
    {
        const double rp = (double) w - 1.0 - delaySamples;
        const int i0 = (int) std::floor (rp);
        const double f = rp - (double) i0;
        const double a = pos[(size_t) (i0 & mask)], b = pos[(size_t) ((i0 + 1) & mask)];
        return a + f * (b - a);
    }

    float tapeAt (double delaySamples) const
    {
        const double rp = (double) w - 1.0 - delaySamples;
        const int i = (int) std::floor (rp);
        const float f = (float) (rp - (double) i);
        const float xm1 = tape[(size_t) ((i - 1) & mask)], x0 = tape[(size_t) (i & mask)];
        const float x1 = tape[(size_t) ((i + 1) & mask)], x2 = tape[(size_t) ((i + 2) & mask)];
        const float c1 = 0.5f * (x1 - xm1);
        const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
        const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * f + c2) * f + c1) * f + x0;
    }

    template <size_t N>
    static float lookup (const std::array<float, N>& t, double phase)
    {
        const double p = phase * (double) N;
        const int i = (int) p;
        const float f = (float) (p - i);
        return t[(size_t) i % N] + f * (t[(size_t) (i + 1) % N] - t[(size_t) i % N]);
    }

    // Head bump and gap loss move with tape speed: slower tape = darker, lower bump.
    void updateTone()
    {
        const float s = speedNorm();
        const float key = std::round (s * 200.0f) + (float) age * 1000.0f;
        if (key == lastTone) return;
        lastTone = key;
        bump.peak (sr, 70.0 + 70.0 * s, 1.1, 2.5);
        const double gap = 4200.0 + 4800.0 * s;
        gapLP1.lowPass (sr, gap, 0.6);
        gapLP2.lowPass (sr, gap * 1.6, 0.5);
        ageLP.lowPass (sr, std::min (sr * 0.45, 14000.0 * ageCut * (0.6 + 0.4 * s)), 0.707);
    }

    static constexpr float playbackLevel = 0.7f;
    double sr = 48000.0;
    int size = 0, mask = 0, w = 0;
    std::vector<float> tape;
    std::vector<double> pos;
    double pNow = 0, speed = 0.0001, targetSpeed = 0.0001;
    double d[3] { 1, 2, 3 };
    double capPh = 0, rollPh = 0;
    bool headOn[3] { true, false, false };
    bool splice = true, echoIn = true;
    Age age = Age::Used;
    float headMix = 1, fbGain = 0, fbState = 0, wfDepth = 1, hissLevel = 0, ageCut = 1, wearDepth = 0.4f, speedC = 0, lastTone = -1;

    Biquad preEmph, deEmph, bump, gapLP1, gapLP2, ageLP;
    OnePoleHP recHP, playHP, hissHP;
    OnePoleLP scrapeLP;
    DCBlocker dc;
    Noise noise;
    std::array<float, 64> stretch {};
    std::array<float, 512> oxide {};
};

} // namespace vc
