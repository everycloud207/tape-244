#pragma once

// Three-spring reverb tank.
//
// A spring is a dispersive waveguide: high frequencies travel faster than lows, so every
// reflection arrives as a falling "chirp" - that's the boing/drip. Each spring here is a
// delay loop (the spring's travel time) with a long cascade of stretched all-pass filters
// inside it (the dispersion), damping, and a little random tension wobble. The tank is
// driven through a coil (no lows, lifted mids) and picked up the same way.

#include "Common.h"

namespace vc
{

class SpringTank
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        K = std::max (1, (int) std::lround (sr / 8400.0));   // stretched all-pass: dispersion below ~4.2 kHz
        static constexpr double springMs[numSprings] = { 33.7, 39.1, 44.3 };
        for (int s = 0; s < numSprings; ++s)
        {
            auto& sp = springs[(size_t) s];
            sp.loopDelay = springMs[s] * 0.001 * sr;
            sp.line.prepare ((int) (sp.loopDelay + sr * 0.01));
            for (auto& ap : sp.ap) ap.prepare (K);
            sp.damp.set (sr, 4800.0);
            sp.lowLoss.set (sr, 90.0);
            sp.wobblePh = 0.37 * s;
        }
        driveHP.highPass (sr, 220.0, 0.6);
        driveMid.peak (sr, 1300.0, 0.8, 3.0);
        pickupLP.lowPass (sr, 5200.0, 0.6);
        pickupHP.set (sr, 120.0);
        setDecay (2.6);
        reset();
    }

    void reset()
    {
        for (auto& sp : springs)
        {
            sp.line.reset(); sp.fb = 0; sp.damp.reset(); sp.lowLoss.reset();
            for (auto& ap : sp.ap) ap.reset();
        }
        driveHP.reset(); driveMid.reset(); pickupLP.reset(); pickupHP.reset();
    }

    void setDecay (double rt60)
    {
        for (auto& sp : springs)
        {
            const double dispersion = numStages * K * (1.0 - apCoef) / (1.0 + apCoef) * 0.5;   // average group delay
            const double loopSeconds = (sp.loopDelay + dispersion) / sr;
            sp.g = (float) std::pow (10.0, -3.0 * loopSeconds / rt60);
        }
    }

    inline float process (float x)
    {
        // Driver: transducer coil, tank input clips gently when hit hard
        x = driveMid.process (driveHP.process (x));
        x = std::tanh (x * 1.4f) / 1.4f;

        float out = 0;
        for (size_t s = 0; s < springs.size(); ++s)
        {
            auto& sp = springs[s];
            float v = x * 0.6f + sp.fb;
            for (auto& ap : sp.ap) v = ap.process (v, apCoef);
            v = sp.damp.process (v);
            v = sp.lowLoss.process (v);

            sp.line.push (v);
            sp.wobblePh += 2 * pi * 0.31 / sr;
            const float wob = (float) (std::sin (sp.wobblePh) * 0.0009 * sr * 0.001);   // ~0.9 ms of tension drift
            const float y = sp.line.tapLinear ((float) sp.loopDelay - 1.0f + wob);
            sp.fb = -sp.g * y;                                  // reflection at the far end inverts
            out += y;
        }
        out = pickupLP.process (pickupHP.process (out)) * 0.9f;
        return out;
    }

private:
    static constexpr int numSprings = 3, numStages = 60;
    static constexpr float apCoef = -0.55f;   // negative: lows travel slower, so each echo is a falling chirp

    /** First-order all-pass with each unit delay "stretched" to K samples. */
    struct StretchedAP
    {
        std::vector<float> xh, yh;
        int idx = 0, k = 1;
        void prepare (int K) { k = K; xh.assign ((size_t) K, 0.0f); yh.assign ((size_t) K, 0.0f); idx = 0; }
        void reset() { std::fill (xh.begin(), xh.end(), 0.0f); std::fill (yh.begin(), yh.end(), 0.0f); idx = 0; }
        inline float process (float x, float a)
        {
            const float xk = xh[(size_t) idx], yk = yh[(size_t) idx];
            const float y = a * x + xk - a * yk;
            xh[(size_t) idx] = x; yh[(size_t) idx] = y;
            if (++idx >= k) idx = 0;
            return y;
        }
    };

    struct Spring
    {
        DelayLine line;
        std::array<StretchedAP, numStages> ap;
        OnePoleLP damp;
        OnePoleHP lowLoss;
        double loopDelay = 1000, wobblePh = 0;
        float g = 0.8f, fb = 0;
    };

    double sr = 48000.0;
    int K = 6;
    std::array<Spring, numSprings> springs;
    Biquad driveHP, driveMid, pickupLP;
    OnePoleHP pickupHP;
};

} // namespace vc
