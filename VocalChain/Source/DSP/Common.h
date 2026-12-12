#pragma once

// Small, dependency-free DSP helpers shared by every module.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace vc
{
constexpr double pi = 3.14159265358979323846;

inline float dbToGain (float db)  { return std::pow (10.0f, db * 0.05f); }
inline float gainToDb (float g)   { return 20.0f * std::log10 (std::max (g, 1.0e-9f)); }

/** One-pole smoothing coefficient for a time constant in seconds. */
inline float timeCoef (double sr, double seconds)
{
    return seconds <= 0.0 ? 0.0f : (float) std::exp (-1.0 / (sr * seconds));
}

//==============================================================================
/** RBJ cookbook biquad, transposed direct form II. */
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    float z1 = 0, z2 = 0;

    void reset() { z1 = z2 = 0; }

    inline float process (float x)
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

    void bypass() { b0 = 1; b1 = b2 = a1 = a2 = 0; }

    static double clampF (double sr, double f) { return std::clamp (f, 5.0, sr * 0.45); }

    void setN (double B0, double B1, double B2, double A0, double A1, double A2)
    {
        b0 = (float) (B0 / A0); b1 = (float) (B1 / A0); b2 = (float) (B2 / A0);
        a1 = (float) (A1 / A0); a2 = (float) (A2 / A0);
    }

    void lowPass (double sr, double f, double q)
    {
        const double w = 2 * pi * clampF (sr, f) / sr, c = std::cos (w), al = std::sin (w) / (2 * q);
        setN ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al);
    }

    void highPass (double sr, double f, double q)
    {
        const double w = 2 * pi * clampF (sr, f) / sr, c = std::cos (w), al = std::sin (w) / (2 * q);
        setN ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
    }

    void peak (double sr, double f, double q, double db)
    {
        const double A = std::pow (10.0, db / 40.0);
        const double w = 2 * pi * clampF (sr, f) / sr, c = std::cos (w), al = std::sin (w) / (2 * q);
        setN (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }

    void lowShelf (double sr, double f, double q, double db)
    {
        const double A = std::pow (10.0, db / 40.0);
        const double w = 2 * pi * clampF (sr, f) / sr, c = std::cos (w), al = std::sin (w) / (2 * q);
        const double sq = 2 * std::sqrt (A) * al;
        setN (A * ((A + 1) - (A - 1) * c + sq), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - sq),
              (A + 1) + (A - 1) * c + sq, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - sq);
    }

    void highShelf (double sr, double f, double q, double db)
    {
        const double A = std::pow (10.0, db / 40.0);
        const double w = 2 * pi * clampF (sr, f) / sr, c = std::cos (w), al = std::sin (w) / (2 * q);
        const double sq = 2 * std::sqrt (A) * al;
        setN (A * ((A + 1) + (A - 1) * c + sq), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sq),
              (A + 1) - (A - 1) * c + sq, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sq);
    }
};

/** First-order high-pass (6 dB/oct). */
struct OnePoleHP
{
    float a = 0, x1 = 0, y1 = 0;
    void set (double sr, double f) { a = (float) std::exp (-2 * pi * Biquad::clampF (sr, f) / sr); }
    void reset() { x1 = y1 = 0; }
    inline float process (float x) { const float y = a * (y1 + x - x1); x1 = x; y1 = y; return y; }
};

/** First-order low-pass. */
struct OnePoleLP
{
    float a = 0, z = 0;
    void set (double sr, double f) { a = (float) std::exp (-2 * pi * Biquad::clampF (sr, f) / sr); }
    void reset() { z = 0; }
    inline float process (float x) { z = x + a * (z - x); return z; }
};

struct DCBlocker
{
    float r = 0.9995f, x1 = 0, y1 = 0;
    void prepare (double sr) { r = (float) std::exp (-2 * pi * 8.0 / sr); x1 = y1 = 0; }
    inline float process (float x) { const float y = x - x1 + r * y1; x1 = x; y1 = y; return y; }
};

/** Linear parameter ramp, for zipper-free gain changes. */
struct Ramp
{
    float cur = 0, target = 0, step = 0;
    int left = 0, len = 64;

    void prepare (double sr, double seconds, float value)
    {
        len = std::max (1, (int) (sr * seconds));
        cur = target = value; left = 0; step = 0;
    }
    void set (float t)
    {
        if (t == target) return;
        target = t; left = len; step = (target - cur) / (float) len;
    }
    void snap (float v) { cur = target = v; left = 0; }
    inline float next()
    {
        if (left > 0) { cur += step; if (--left == 0) cur = target; }
        return cur;
    }
    bool isRamping() const { return left > 0; }
};

//==============================================================================
/** Power-of-two circular delay line with integer, linear and Hermite reads. */
struct DelayLine
{
    std::vector<float> buf;
    int mask = 0, w = 0;

    void prepare (int maxSamples)
    {
        int size = 1;
        while (size < maxSamples + 4) size <<= 1;
        buf.assign ((size_t) size, 0.0f);
        mask = size - 1; w = 0;
    }
    void reset() { std::fill (buf.begin(), buf.end(), 0.0f); w = 0; }

    inline void push (float x) { buf[(size_t) w] = x; w = (w + 1) & mask; }

    /** Sample written d samples ago (d >= 1 means before the latest push). */
    inline float tap (int d) const { return buf[(size_t) ((w - 1 - d) & mask)]; }

    inline float tapLinear (float d) const
    {
        const int i = (int) d; const float f = d - (float) i;
        const float a = tap (i), b = tap (i + 1);
        return a + f * (b - a);
    }

    inline float tapHermite (float d) const
    {
        const int i = (int) d; const float f = d - (float) i;
        const float xm1 = tap (i - 1), x0 = tap (i), x1 = tap (i + 1), x2 = tap (i + 2);
        const float c1 = 0.5f * (x1 - xm1);
        const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
        const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * f + c2) * f + c1) * f + x0;
    }
};

/** Cheap xorshift noise in [-1, 1]. */
struct Noise
{
    uint32_t s = 22222;
    inline float next()
    {
        s ^= s << 13; s ^= s >> 17; s ^= s << 5;
        return (float) s * (2.0f / 4294967295.0f) - 1.0f;
    }
};

//==============================================================================
/** Soft knee gain computer. Returns gain reduction in dB (positive). */
inline float kneeGR (float overDb, float ratio, float kneeDb)
{
    const float slope = 1.0f - 1.0f / ratio;
    if (2.0f * overDb < -kneeDb) return 0.0f;
    if (2.0f * std::abs (overDb) <= kneeDb)
    {
        const float t = overDb + kneeDb * 0.5f;
        return slope * t * t / (2.0f * kneeDb);
    }
    return slope * overDb;
}

/** log(cosh(x)) without overflow. */
inline double logCosh (double x)
{
    const double a = std::abs (x);
    return a + std::log1p (std::exp (-2.0 * a)) - 0.69314718055994530942;
}

} // namespace vc
