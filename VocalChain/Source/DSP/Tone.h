#pragma once

// Program EQ (passive program equaliser + mid dip), Tape Echo and Plate 140.

#include "Common.h"

namespace vc
{

//==============================================================================
/** Program EQ - passive tube program equaliser. Low boost and low attenuation can be
    used together at the same frequency (the famous "low end trick": the attenuation
    corner sits higher, so you get weight below and a dip above). High boost with
    bandwidth, high attenuation shelf, plus the companion mid unit's dip for mud.
    A tube make-up stage follows, as the passive network loses ~16 dB. */
class ProgramEQ
{
public:
    static constexpr float lowFreqs[]   = { 20, 30, 60, 100 };
    static constexpr float highFreqs[]  = { 3000, 4000, 5000, 8000, 10000, 12000, 16000 };
    static constexpr float attenFreqs[] = { 5000, 10000, 20000 };
    static constexpr float dipFreqs[]   = { 200, 300, 500, 700, 1000, 1500, 2000, 3000, 4000, 5000, 7000 };

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        for (auto& d : dc) d.prepare (sr);
        dirty = true;
        reset();
    }

    void reset() { for (auto& c : ch) for (auto* f : { &c.lb, &c.la, &c.hb, &c.ha, &c.dip }) f->reset(); }

    struct Settings
    {
        int lowFreq = 2; float lowBoost = 0, lowAtten = 0;
        int highFreq = 4; float bandwidth = 5, highBoost = 0;
        int attenFreq = 2; float highAtten = 0;
        int dipFreq = 1; float dip = 0;

        bool operator!= (const Settings& o) const
        {
            return lowFreq != o.lowFreq || lowBoost != o.lowBoost || lowAtten != o.lowAtten
                || highFreq != o.highFreq || bandwidth != o.bandwidth || highBoost != o.highBoost
                || attenFreq != o.attenFreq || highAtten != o.highAtten || dipFreq != o.dipFreq || dip != o.dip;
        }
    };

    void setParams (const Settings& s)
    {
        if (! dirty && ! (s != cur)) return;
        cur = s; dirty = false;

        const double lf = lowFreqs[std::clamp (s.lowFreq, 0, 3)];
        const double hf = highFreqs[std::clamp (s.highFreq, 0, 6)];
        const double af = attenFreqs[std::clamp (s.attenFreq, 0, 2)];
        const double df = dipFreqs[std::clamp (s.dipFreq, 0, 10)];
        // Bandwidth 0 = sharp, 10 = broad
        const double q = 2.5 * std::pow (0.35 / 2.5, s.bandwidth / 10.0);

        for (auto& c : ch)
        {
            c.lb.lowShelf (sr, lf, 0.9, s.lowBoost * 1.35);        // up to +13.5 dB
            c.la.lowShelf (sr, lf * 2.2, 0.5, -s.lowAtten * 1.75); // up to -17.5 dB
            c.hb.peak (sr, hf, q, s.highBoost * 1.8);              // up to +18 dB
            c.ha.highShelf (sr, af, 0.6, -s.highAtten * 1.6);      // up to -16 dB
            c.dip.peak (sr, df, 1.0, -s.dip * 1.0);                // up to -10 dB
        }
    }

    void process (float* L, float* R, int n)
    {
        float* bufs[2] = { L, R };
        for (int c = 0; c < 2; ++c)
        {
            auto& f = ch[c];
            auto* x = bufs[c];
            for (int i = 0; i < n; ++i)
            {
                float y = f.dip.process (f.ha.process (f.hb.process (f.la.process (f.lb.process (x[i])))));
                y = std::clamp (y, -3.0f, 3.0f);
                y = y + 0.03f * y * y - 0.012f * y * y * y;   // tube make-up amp
                x[i] = dc[c].process (y);
            }
        }
    }

private:
    struct Chan { Biquad lb, la, hb, ha, dip; };
    double sr = 44100.0;
    std::array<Chan, 2> ch;
    std::array<DCBlocker, 2> dc;
    Settings cur;
    bool dirty = true;
};

//==============================================================================
/** Tape Echo - three playback heads on a tape loop. Modes pick which heads you hear,
    Repeat Rate is the motor speed (so changing it glides the pitch, like the real one),
    Intensity is the feedback (it will run away into self-oscillation past ~8),
    Echo Volume, Bass and Treble shape the repeats. Wow & flutter from the transport. */
class TapeEcho
{
public:
    static constexpr float headRatio[3] = { 1.0f, 1.95f, 2.9f };

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        for (auto& c : ch)
        {
            c.line.prepare ((int) (sr * 0.9));
            c.loopHP.set (sr, 110.0);
            c.loopLP.lowPass (sr, 4500.0, 0.6);
            c.inLP.lowPass (sr, 9000.0, 0.7);
        }
        vol.prepare (sr, 0.03, 0.0f);
        speedC = timeCoef (sr, 0.25);
        driftC = timeCoef (sr, 0.4);
        delay1 = targetDelay1 = (float) (0.12 * sr);
        lastBass = lastTreble = -100;
        reset();
    }

    void reset()
    {
        for (auto& c : ch) { c.line.reset(); c.loopHP.reset(); c.loopLP.reset(); c.inLP.reset(); c.bass.reset(); c.treble.reset(); }
        wowPh = flutPh = 0; drift = driftTarget = 0; driftCount = 0;
        delay1 = targetDelay1;
    }

    void setParams (int mode, float rate, float intensity, float volume, float bassDb, float trebleDb, float wowAmt)
    {
        // Modes 1-3: single heads. 4: 2+3, 5: 1+3, 6: 1+2, 7: all three.
        static constexpr bool modes[7][3] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 }, { 0, 1, 1 },
                                              { 1, 0, 1 }, { 1, 1, 0 }, { 1, 1, 1 } };
        const int m = std::clamp (mode, 0, 6);
        nHeads = 0;
        for (int h = 0; h < 3; ++h) { heads[h] = modes[m][h]; nHeads += heads[h] ? 1 : 0; }
        headNorm = 1.0f / std::sqrt ((float) std::max (1, nHeads));

        // Rate 0 (slow motor) .. 10 (fast): head 1 from 200 ms down to 55 ms
        targetDelay1 = (float) (sr * 0.200 * std::pow (0.055 / 0.200, std::clamp (rate, 0.0f, 10.0f) / 10.0));
        fb = std::clamp (intensity, 0.0f, 10.0f) / 10.0f * 1.15f;
        vol.set (std::pow (std::clamp (volume, 0.0f, 10.0f) / 10.0f, 1.5f) * 1.4f);
        wow = std::clamp (wowAmt, 0.0f, 10.0f) / 10.0f;

        if (bassDb != lastBass || trebleDb != lastTreble)
        {
            lastBass = bassDb; lastTreble = trebleDb;
            for (auto& c : ch) { c.bass.lowShelf (sr, 150.0, 0.7, bassDb); c.treble.highShelf (sr, 3500.0, 0.7, trebleDb); }
        }
    }

    void process (float* L, float* R, int n)
    {
        float* bufs[2] = { L, R };
        const double twoPi = 2 * pi;
        const double wowInc = twoPi * 0.6 / sr, flutInc = twoPi * 5.7 / sr;
        const float msToSamp = (float) (sr * 0.001);
        const int driftPeriod = std::max (1, (int) (sr * 0.5));

        for (int i = 0; i < n; ++i)
        {
            delay1 = targetDelay1 + speedC * (delay1 - targetDelay1);

            if (--driftCount <= 0) { driftCount = driftPeriod; driftTarget = noise.next(); }
            drift = driftTarget + driftC * (drift - driftTarget);
            wowPh += wowInc;  if (wowPh > twoPi) wowPh -= twoPi;
            flutPh += flutInc; if (flutPh > twoPi) flutPh -= twoPi;
            const float mod = wow * msToSamp * (1.6f * (float) std::sin (wowPh) + 0.8f * drift + 0.18f * (float) std::sin (flutPh));

            const float g = vol.next();
            for (int c = 0; c < 2; ++c)
            {
                auto& s = ch[c];
                float sum = 0;
                for (int h = 0; h < 3; ++h)
                    if (heads[h])
                        sum += s.line.tapHermite (std::max (2.0f, (delay1 + mod + 2.0f) * headRatio[h]));
                sum *= headNorm;

                float loop = s.loopLP.process (s.loopHP.process (sum)) * fb;
                const float in = s.inLP.process (bufs[c][i]);
                s.line.push (std::tanh (in + loop));         // tape saturates on record

                const float wet = s.treble.process (s.bass.process (sum));
                bufs[c][i] += wet * g;
            }
        }
    }

private:
    struct Chan { DelayLine line; OnePoleHP loopHP; Biquad loopLP, inLP, bass, treble; };
    double sr = 44100.0;
    std::array<Chan, 2> ch;
    Ramp vol;
    Noise noise;
    bool heads[3] = { true, false, false };
    int nHeads = 1, driftCount = 0;
    float headNorm = 1, fb = 0, wow = 0, delay1 = 0, targetDelay1 = 0, speedC = 0;
    float drift = 0, driftTarget = 0, driftC = 0, lastBass = -100, lastTreble = -100;
    double wowPh = 0, flutPh = 0;
};

//==============================================================================
/** Plate 140 - a steel plate reverb. Built on Dattorro's plate topology (input
    diffusion into a figure-of-eight tank with modulated all-passes), tuned bright and
    dense like a real plate. Decay works like the plate's damper (0.5-6 s). Pre-delay,
    low cut and high cut shape the send; Mix sets the blend. */
class Plate140
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        scale = sr / 29761.0;
        auto S = [this] (int n) { return (int) std::round (n * scale); };

        preDelay.prepare ((int) (sr * 0.25));
        for (int k = 0; k < 4; ++k) inAP[k].prepare (S (inLens[k]));
        apA.prepare (S (672) + S (32)); apB.prepare (S (908) + S (32));
        dA1.prepare (S (4453)); dB1.prepare (S (4217));
        apA2.prepare (S (1800)); apB2.prepare (S (2656));
        dA2.prepare (S (3720)); dB2.prepare (S (3163));

        for (int k = 0; k < 4; ++k) inLensS[k] = S (inLens[k]);
        lenA = (float) S (672); lenB = (float) S (908);
        lenA2 = S (1800); lenB2 = S (2656);
        lenDA1 = S (4453); lenDB1 = S (4217); lenDA2 = S (3720); lenDB2 = S (3163);
        for (int k = 0; k < 7; ++k) { tapsL[k] = S (tapL[k]); tapsR[k] = S (tapR[k]); }
        excursion = (float) (16 * scale);

        mix.prepare (sr, 0.03, 0.0f);
        lfoInc = 2 * pi * 0.9 / sr;
        lastLow = lastHigh = -1;
        reset();
    }

    void reset()
    {
        for (auto* d : { &preDelay, &inAP[0], &inAP[1], &inAP[2], &inAP[3], &apA, &apB, &dA1, &dB1, &apA2, &apB2, &dA2, &dB2 })
            d->reset();
        lowCut.reset(); hiCut.reset(); dampA = dampB = 0; fbA = fbB = 0; lfo = 0;
    }

    void setParams (float decaySeconds, float preDelayMs, float lowCutHz, float highCutHz, float mix01)
    {
        // Each trip round the tank is ~0.725 s at the design rate, with four decay gains in it
        const double rt = std::clamp ((double) decaySeconds, 0.3, 8.0);
        decay = (float) std::min (0.985, std::pow (10.0, -3.0 * 0.18135 / rt));
        decayDiff2 = std::clamp (decay + 0.15f, 0.25f, 0.5f);
        preSamples = std::clamp ((int) (preDelayMs * 0.001 * sr), 0, (int) (sr * 0.24));
        if (lowCutHz != lastLow)   { lastLow = lowCutHz; lowCut.highPass (sr, lowCutHz, 0.707); }
        if (highCutHz != lastHigh)
        {
            lastHigh = highCutHz;
            hiCut.lowPass (sr, highCutHz, 0.707);
            damp = (float) std::exp (-2 * pi * Biquad::clampF (sr, highCutHz * 1.2) / sr);
        }
        mix.set (std::clamp (mix01, 0.0f, 1.0f));
    }

    void process (float* L, float* R, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            const float m = mix.next();
            const float dryG = std::min (1.0f, 2.0f * (1.0f - m));
            const float wetG = std::min (1.0f, 2.0f * m);

            float x = 0.5f * (L[i] + R[i]);
            preDelay.push (x);
            x = preSamples > 0 ? preDelay.tap (preSamples - 1) : x;
            x = hiCut.process (lowCut.process (x));

            // Input diffusion
            x = allpass (inAP[0], inLensS[0], x, 0.75f);
            x = allpass (inAP[1], inLensS[1], x, 0.75f);
            x = allpass (inAP[2], inLensS[2], x, 0.625f);
            x = allpass (inAP[3], inLensS[3], x, 0.625f);

            lfo += lfoInc; if (lfo > 2 * pi) lfo -= 2 * pi;
            const float modA = excursion * (float) std::sin (lfo);
            const float modB = excursion * (float) std::cos (lfo);

            // Tank, left half
            float a = x + fbB;
            a = allpassMod (apA, lenA + modA, a, -0.70f);
            dA1.push (a);
            a = dA1.tap (lenDA1 - 1);
            dampA = a + damp * (dampA - a);
            a = dampA * decay;
            a = allpass (apA2, lenA2, a, decayDiff2);
            dA2.push (a);
            const float newFbA = dA2.tap (lenDA2 - 1) * decay;

            // Tank, right half
            float b = x + fbA;
            b = allpassMod (apB, lenB + modB, b, -0.70f);
            dB1.push (b);
            b = dB1.tap (lenDB1 - 1);
            dampB = b + damp * (dampB - b);
            b = dampB * decay;
            b = allpass (apB2, lenB2, b, decayDiff2);
            dB2.push (b);
            const float newFbB = dB2.tap (lenDB2 - 1) * decay;

            fbA = newFbA; fbB = newFbB;

            float wl = dB1.tap (tapsL[0]) + dB1.tap (tapsL[1]) - apB2.tap (tapsL[2]) + dB2.tap (tapsL[3])
                     - dA1.tap (tapsL[4]) - apA2.tap (tapsL[5]) - dA2.tap (tapsL[6]);
            float wr = dA1.tap (tapsR[0]) + dA1.tap (tapsR[1]) - apA2.tap (tapsR[2]) + dA2.tap (tapsR[3])
                     - dB1.tap (tapsR[4]) - apB2.tap (tapsR[5]) - dB2.tap (tapsR[6]);

            L[i] = L[i] * dryG + wl * 0.6f * wetG;
            R[i] = R[i] * dryG + wr * 0.6f * wetG;
        }
    }

private:
    // Schroeder all-pass, delay line holds the internal state
    static float allpass (DelayLine& d, int len, float x, float g)
    {
        const float z = d.tap (len - 1);
        const float w = x + g * z;
        d.push (w);
        return z - g * w;
    }
    static float allpassMod (DelayLine& d, float len, float x, float g)
    {
        const float z = d.tapLinear (len - 1.0f);
        const float w = x + g * z;
        d.push (w);
        return z - g * w;
    }

    static constexpr int inLens[4] = { 142, 107, 379, 277 };
    static constexpr int tapL[7] = { 266, 2974, 1913, 1996, 1990, 187, 1066 };
    static constexpr int tapR[7] = { 353, 3627, 1228, 2673, 2111, 335, 121 };

    double sr = 44100.0, scale = 1.0, lfo = 0, lfoInc = 0;
    DelayLine preDelay, inAP[4], apA, apB, dA1, dB1, apA2, apB2, dA2, dB2;
    int inLensS[4] {}, lenA2 = 0, lenB2 = 0, lenDA1 = 0, lenDB1 = 0, lenDA2 = 0, lenDB2 = 0;
    int tapsL[7] {}, tapsR[7] {}, preSamples = 0;
    float lenA = 0, lenB = 0, excursion = 0;
    float decay = 0.5f, decayDiff2 = 0.5f, damp = 0.3f, dampA = 0, dampB = 0, fbA = 0, fbB = 0;
    float lastLow = -1, lastHigh = -1;
    Biquad lowCut, hiCut;
    Ramp mix;
};

} // namespace vc
