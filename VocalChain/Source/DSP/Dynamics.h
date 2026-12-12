#pragma once

// Preamp 73, FET 76, Opto 2A and the De-esser.

#include "Common.h"

namespace vc
{

//==============================================================================
/** Preamp 73 - class-A transistor mic pre with input/output transformers.
    Stepped gain, 18 dB/oct high-pass, asymmetric saturation (even + odd harmonics)
    with first-order antiderivative anti-aliasing, and the transformers' slight
    low-end weight. */
class Preamp73
{
public:
    static constexpr float driveSteps[] = { 0, 5, 10, 15, 20, 25, 30 };
    static constexpr float hpfFreqs[]   = { 0, 50, 80, 160, 300 };

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        drive.prepare (sr, 0.03, 1.0f);
        out.prepare (sr, 0.03, 1.0f);
        for (auto& c : ch) { c.dc.prepare (sr); c.lfBump.lowShelf (sr, 70.0, 0.7, 0.6); c.hfRoll.set (sr, 30000.0); }
        lastHpf = -1;
        reset();
    }

    void reset()
    {
        for (auto& c : ch) { c.hp1.reset(); c.hp2.reset(); c.dc.x1 = c.dc.y1 = 0; c.lfBump.reset(); c.hfRoll.reset(); c.x1 = 0; }
    }

    void setParams (int driveIdx, int hpfIdx, float outDb)
    {
        drive.set (dbToGain (driveSteps[std::clamp (driveIdx, 0, 6)]));
        out.set (dbToGain (outDb));
        hpfIdx = std::clamp (hpfIdx, 0, 4);
        if (hpfIdx != lastHpf)
        {
            lastHpf = hpfIdx;
            for (auto& c : ch)
            {
                if (hpfIdx == 0) { c.hp1.a = 0; c.hp2.bypass(); hpfOn = false; }
                else
                {
                    // 3rd-order Butterworth = 1st-order + 2nd-order (Q = 1)
                    c.hp1.set (sr, hpfFreqs[hpfIdx]);
                    c.hp2.highPass (sr, hpfFreqs[hpfIdx], 1.0);
                    hpfOn = true;
                }
            }
        }
    }

    void process (float* L, float* R, int n)
    {
        float* bufs[2] = { L, R };
        for (int i = 0; i < n; ++i)
        {
            const float g = drive.next(), o = out.next();
            for (int c = 0; c < 2; ++c)
            {
                auto& s = ch[c];
                float x = bufs[c][i];
                if (hpfOn) x = s.hp2.process (s.hp1.process (x));
                x = s.lfBump.process (x * g);
                x = shapeADAA (s, x);
                x = s.dc.process (x);
                bufs[c][i] = x * o;
            }
        }
    }

private:
    struct Chan { OnePoleHP hp1; Biquad hp2, lfBump; OnePoleLP hfRoll; DCBlocker dc; float x1 = 0; };

    // Transfer curve: s(u) = (tanh(k u + b) - tanh b) / (k (1 - tanh^2 b)), unity gain at 0.
    static constexpr double k = 0.75, b = 0.22;

    static double shape (double x)
    {
        const double tb = std::tanh (b);
        return (std::tanh (k * x + b) - tb) / (k * (1.0 - tb * tb));
    }
    static double antiderivative (double x)
    {
        const double tb = std::tanh (b);
        return (logCosh (k * x + b) / k - tb * x) / (k * (1.0 - tb * tb));
    }

    // Anti-aliasing applied to the distortion only (the residual s(x) - x), so the clean
    // part of the signal passes at full bandwidth.
    static float shapeADAA (Chan& s, float xf)
    {
        const double x = xf, x1 = s.x1;
        s.x1 = xf;
        const double d = x - x1;
        double resid;
        if (std::abs (d) < 1.0e-4) resid = shape (0.5 * (x + x1)) - 0.5 * (x + x1);
        else resid = ((antiderivative (x) - 0.5 * x * x) - (antiderivative (x1) - 0.5 * x1 * x1)) / d;
        return (float) (x + resid);
    }

    double sr = 44100.0;
    Ramp drive, out;
    std::array<Chan, 2> ch;
    int lastHpf = -1;
    bool hpfOn = false;
};

//==============================================================================
/** FET 76 - feed-forward FET limiting amplifier.
    Fixed threshold: Input drives into it, Output makes up. Attack 1-7 is slow to fast
    (800 us .. 20 us), Release 1-7 is slow to fast (1.1 s .. 50 ms), like the knobs on
    the original. Ratios 4/8/12/20 and all-buttons-in. The FET adds its own mostly
    2nd-harmonic distortion, more as it works harder. */
class FET76
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        in.prepare (sr, 0.03, 1.0f);
        out.prepare (sr, 0.03, 1.0f);
        for (auto& d : dc) d.prepare (sr);
        reset();
    }

    void reset() { env = 0; gr = 0; for (auto& d : dc) d.x1 = d.y1 = 0; }

    void setParams (float inDb, float outDb, float attack17, float release17, int ratioIdx)
    {
        in.set (dbToGain (inDb));
        out.set (dbToGain (outDb));
        const double a = 800e-6 * std::pow (20e-6 / 800e-6, (std::clamp (attack17, 1.0f, 7.0f) - 1.0) / 6.0);
        const double r = 1.1 * std::pow (0.05 / 1.1, (std::clamp (release17, 1.0f, 7.0f) - 1.0) / 6.0);
        allButtons = ratioIdx >= 4;
        static constexpr float ratios[] = { 4, 8, 12, 20, 20 };
        static constexpr float knees[]  = { 9, 6, 4, 3, 1 };
        ratio = ratios[std::clamp (ratioIdx, 0, 4)];
        knee  = knees [std::clamp (ratioIdx, 0, 4)];
        // All-buttons: the bias shifts, attack gets lazier and release snaps back faster
        atkC = timeCoef (sr, allButtons ? a * 2.5 : a);
        relC = timeCoef (sr, allButtons ? r * 0.7 : r);
        relSlowC = timeCoef (sr, (allButtons ? r * 0.7 : r) * 3.0);
    }

    void process (float* L, float* R, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            const float gi = in.next(), go = out.next();
            float l = L[i] * gi, r = R[i] * gi;

            const float detDb = gainToDb (std::max (std::abs (l), std::abs (r)));
            const float over = detDb - threshold;
            float target = kneeGR (over, ratio, knee);
            if (allButtons && over > 0.0f) target += std::min (6.0f, 0.2f * over);   // over-compression

            // Program-dependent release: short peaks recover quickly, sustained GR slower
            if (target > gr) gr = target + atkC * (gr - target);
            else             gr = target + (gr > 6.0f ? relSlowC : relC) * (gr - target);

            const float g = dbToGain (-gr);
            const float dist = (allButtons ? 0.06f : 0.02f) + 0.004f * std::min (gr, 20.0f);
            float* bufs[2] = { &l, &r };
            for (int c = 0; c < 2; ++c)
            {
                float y = *bufs[c] * g;
                y = y + dist * y * y;                  // FET: mostly 2nd harmonic
                y = dc[c].process (y);
                y = 1.6f * std::tanh (y * 0.625f);     // output transformer / line amp headroom
                *bufs[c] = y;
            }
            L[i] = l * go;
            R[i] = r * go;
        }
        meterGR = gr;
    }

    float meterGR = 0;

private:
    double sr = 44100.0;
    Ramp in, out;
    std::array<DCBlocker, 2> dc;
    static constexpr float threshold = -20.0f;
    float ratio = 4, knee = 9, atkC = 0, relC = 0, relSlowC = 0, env = 0, gr = 0;
    bool allButtons = false;
};

//==============================================================================
/** Opto 2A - tube leveling amplifier with an electro-optical (T4) attenuator.
    Feedback topology: the side-chain listens to the output. The T4 cell's light panel
    attacks in ~10 ms and releases in two stages - about half in 60 ms, the rest over
    0.5-5 s depending on how long and hard it has been working. Compress ~3:1, Limit
    much harder. The side-chain has a gentle HF emphasis, as on the original. */
class Opto2A
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        gain.prepare (sr, 0.03, 1.0f);
        scGain.prepare (sr, 0.03, 1.0f);
        atkC = timeCoef (sr, 0.010);
        fastRelC = timeCoef (sr, 0.060);
        chargeC = timeCoef (sr, 3.0);
        dischargeC = timeCoef (sr, 8.0);
        detC = timeCoef (sr, 0.004);
        scEmph.highShelf (sr, 3000.0, 0.7, 4.0);
        for (auto& d : dc) d.prepare (sr);
        reset();
    }

    void reset()
    {
        fast = slow = charge = det = 0; lastOut = 0; scEmph.reset();
        for (auto& d : dc) d.x1 = d.y1 = 0;
    }

    void setParams (float peakReduction, float gain0to100, bool limit)
    {
        scGain.set (dbToGain (-6.0f + peakReduction * 0.45f));
        gain.set (dbToGain ((gain0to100 - 50.0f) * 0.5f));
        ratio = limit ? 12.0f : 3.0f;
        knee  = limit ? 4.0f : 12.0f;
    }

    void process (float* L, float* R, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            const float sg = scGain.next(), mg = gain.next();

            // Side chain from the previous output sample (feedback)
            const float sc = scEmph.process (lastOut * sg);
            det = sc * sc + detC * (det - sc * sc);
            const float levelDb = 10.0f * std::log10 (std::max (det * 2.0f, 1.0e-12f));
            const float target = kneeGR (levelDb - threshold, ratio, knee);

            fast = target + (target > fast ? atkC : fastRelC) * (fast - target);

            if (target > 3.0f) charge = 1.0f + chargeC * (charge - 1.0f);
            else               charge *= dischargeC;
            const float slowRelC = timeCoef (sr, 0.5 + 4.5 * charge);
            slow = target + (target > slow ? atkC : slowRelC) * (slow - target);

            gr = 0.5f * (fast + slow);
            const float g = dbToGain (-gr);

            const float l = L[i] * g, r = R[i] * g;
            lastOut = 0.5f * (l + r);

            L[i] = tube (dc[0], l * mg);
            R[i] = tube (dc[1], r * mg);

            outPower = l * l * mg * mg + 0.9995f * (outPower - l * l * mg * mg);
        }
        meterGR = gr;
        meterOutDb = 10.0f * std::log10 (std::max (outPower, 1.0e-12f));
    }

    float meterGR = 0, meterOutDb = -100;

private:
    // 12AX7 / 12BH7 output stage: gentle, slightly asymmetric
    static float tube (DCBlocker& d, float x)
    {
        x = std::clamp (x, -2.5f, 2.5f);
        const float y = x + 0.05f * x * x - 0.025f * x * x * x;
        return d.process (y);
    }

    double sr = 44100.0;
    Ramp gain, scGain;
    Biquad scEmph;
    std::array<DCBlocker, 2> dc;
    static constexpr float threshold = -20.0f;
    float ratio = 3, knee = 12;
    float atkC = 0, fastRelC = 0, chargeC = 0, dischargeC = 0, detC = 0;
    float fast = 0, slow = 0, charge = 0, det = 0, gr = 0, lastOut = 0, outPower = 0;
};

//==============================================================================
/** De-esser in the style of the classic rack de-essers: Frequency, Threshold, Range,
    Split (only the highs are turned down) or Wide (the whole signal ducks), and Listen
    to hear the side chain. */
class DeEsser
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        atkC = timeCoef (sr, 0.0004);
        relC = timeCoef (sr, 0.050);
        lastFreq = -1;
        reset();
    }

    void reset()
    {
        env = 0; gr = 0; sc.reset();
        for (auto& f : split) f.reset();
    }

    void setParams (float freq, float thresholdDb, float rangeDb, bool wide, bool listenOn)
    {
        if (std::abs (freq - lastFreq) > 0.5f)
        {
            lastFreq = freq;
            sc.highPass (sr, freq, 0.9);
            for (auto& f : split) f.lowPass (sr, freq, 0.707);
        }
        thr = thresholdDb; range = rangeDb; wideMode = wide; listen = listenOn;
    }

    void process (float* L, float* R, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            const float s = sc.process (0.5f * (L[i] + R[i]));
            const float a = std::abs (s);
            env = a + (a > env ? atkC : relC) * (env - a);

            const float over = gainToDb (env) - thr;
            const float target = over > 0 ? std::min (range, over * (1.0f - 1.0f / 6.0f)) : 0.0f;
            gr = target;
            const float g = dbToGain (-gr);

            if (listen) { L[i] = R[i] = s; continue; }

            if (wideMode) { L[i] *= g; R[i] *= g; }
            else
            {
                const float lowL = split[0].process (L[i]), lowR = split[1].process (R[i]);
                L[i] = lowL + (L[i] - lowL) * g;
                R[i] = lowR + (R[i] - lowR) * g;
            }
            peakGR = std::max (peakGR, gr);
        }
        meterGR = peakGR;
        peakGR *= 0.5f;
    }

    float meterGR = 0;

private:
    double sr = 44100.0;
    Biquad sc;
    std::array<Biquad, 2> split;
    float atkC = 0, relC = 0, env = 0, gr = 0, peakGR = 0;
    float thr = -30, range = 8, lastFreq = -1;
    bool wideMode = false, listen = false;
};

} // namespace vc
