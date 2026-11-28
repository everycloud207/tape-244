#pragma once

#include <juce_dsp/juce_dsp.h>
#include <array>
#include <cmath>
#include <vector>

// Building blocks for the cassette signal chain.
// Everything here runs on the audio thread: no allocation outside prepare().

namespace tape
{

// ---------------------------------------------------------------------------
// Fractional delay line with cubic (Hermite) interpolation, used for wow & flutter
// ---------------------------------------------------------------------------
class ModDelay
{
public:
    void prepare (double sampleRate, double maxDelaySeconds)
    {
        auto needed = (int) std::ceil (sampleRate * maxDelaySeconds) + 8;
        int size = 1;
        while (size < needed) size <<= 1;
        buffer.assign ((size_t) size, 0.0f);
        mask = size - 1;
        writePos = 0;
    }

    void reset() { std::fill (buffer.begin(), buffer.end(), 0.0f); writePos = 0; }

    // Push one sample and read back the sample from `delaySamples` ago.
    float process (float in, float delaySamples)
    {
        buffer[(size_t) writePos] = in;

        const float readPos = (float) writePos - delaySamples;
        const int i1 = (int) std::floor (readPos);
        const float frac = readPos - (float) i1;

        const float y0 = buffer[(size_t) ((i1 - 1) & mask)];
        const float y1 = buffer[(size_t) ((i1)     & mask)];
        const float y2 = buffer[(size_t) ((i1 + 1) & mask)];
        const float y3 = buffer[(size_t) ((i1 + 2) & mask)];

        // 4-point Hermite
        const float c0 = y1;
        const float c1 = 0.5f * (y2 - y0);
        const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);

        writePos = (writePos + 1) & mask;
        return ((c3 * frac + c2) * frac + c1) * frac + c0;
    }

private:
    std::vector<float> buffer;
    int mask = 0;
    int writePos = 0;
};

// ---------------------------------------------------------------------------
// RMS level detector (one-pole smoothing of the squared signal)
// ---------------------------------------------------------------------------
class RmsDetector
{
public:
    void prepare (double sampleRate, float timeConstantMs)
    {
        coeff = (float) std::exp (-1.0 / (sampleRate * timeConstantMs * 0.001));
        state = 0.0f;
    }

    void reset() { state = 0.0f; }

    float process (float x)
    {
        state = coeff * state + (1.0f - coeff) * x * x;
        return std::sqrt (state);
    }

private:
    float coeff = 0.0f, state = 0.0f;
};

// ---------------------------------------------------------------------------
// Tape saturation: asymmetric soft clip (bias adds a little even-order colour)
// ---------------------------------------------------------------------------
inline float tapeSaturate (float x)
{
    constexpr float drive = 1.6f;
    constexpr float bias  = 0.12f;
    static const float offset = std::tanh (bias);

    return (std::tanh (drive * x + bias) - offset) / drive;
}

// ---------------------------------------------------------------------------
// Coloured tape hiss
// ---------------------------------------------------------------------------
class HissGenerator
{
public:
    void prepare (double sampleRate, juce::int64 seed)
    {
        random.setSeed (seed);
        // gentle low cut so hiss sits up top, like the real thing
        hpCoeff = (float) std::exp (-2.0 * juce::MathConstants<double>::pi * 900.0 / sampleRate);
        lpCoeff = (float) std::exp (-2.0 * juce::MathConstants<double>::pi * 9000.0 / sampleRate);
        hpState = lpState = prevIn = 0.0f;
    }

    float next()
    {
        const float white = random.nextFloat() * 2.0f - 1.0f;

        // one-pole high-pass
        const float hp = hpCoeff * (hpState + white - prevIn);
        prevIn = white;
        hpState = hp;

        // one-pole low-pass to soften the very top
        lpState = lpCoeff * lpState + (1.0f - lpCoeff) * hp;
        return lpState;
    }

private:
    juce::Random random;
    float hpCoeff = 0.0f, lpCoeff = 0.0f, hpState = 0.0f, lpState = 0.0f, prevIn = 0.0f;
};

} // namespace tape
