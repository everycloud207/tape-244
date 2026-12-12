#pragma once

// The whole unit, mono like the original:
//
//   Input Volume -> input amp (clips when pushed; Peak lamp)
//        |-> direct ------------------------------------------------> output mixer
//        |-> Echo/Normal -> tape machine -> Bass/Treble -> Echo Volume -> output mixer
//        |-> spring tank (direct + echoes, modes 5-12) -> Reverb Volume -> output mixer

#include "TapeMachine.h"
#include "SpringTank.h"

namespace vc
{

class UniverseEchoEngine
{
public:
    struct Settings
    {
        float input = 5;            // 0..10, unity at 5
        int mode = 0;               // 0..11
        float rate = 5, intensity = 4, echoVolume = 6, reverbVolume = 4;
        float bass = 5, treble = 5; // 0..10, flat at 5
        TapeMachine::Age age = TapeMachine::Age::Used;
        bool splice = true, echoIn = true, dry = true;
        float outputDb = 0;
    };

    void prepare (double sampleRate, int maxBlock)
    {
        sr = sampleRate;
        tape.prepare (sr);
        spring.prepare (sr);
        inGain.prepare (sr, 0.03, 1.0f);
        echoGain.prepare (sr, 0.03, 0.0f);
        revGain.prepare (sr, 0.03, 0.0f);
        outGain.prepare (sr, 0.03, 1.0f);
        dryGain.prepare (sr, 0.02, 1.0f);
        revOn.prepare (sr, 0.03, 0.0f);
        dc.prepare (sr);
        inLP.lowPass (sr, 16000.0, 0.707);
        echoBuf.assign ((size_t) maxBlock, 0.0f);
        directBuf.assign ((size_t) maxBlock, 0.0f);
        feedBuf.assign ((size_t) maxBlock, 0.0f);
        lastBass = lastTreble = -100;
        reset();
    }

    void reset()
    {
        tape.reset(); spring.reset(); bass.reset(); treble.reset(); inLP.reset();
        dc.x1 = dc.y1 = 0; x1 = 0;
        for (auto* r : { &inGain, &echoGain, &revGain, &outGain, &dryGain, &revOn }) r->snap (r->target);
    }

    void setParams (const Settings& s)
    {
        const float in = std::clamp (s.input, 0.0f, 10.0f) / 5.0f;
        inGain.set (in * in * in);                                     // 0 = off, 5 = unity, 10 = +18 dB

        TapeMachine::Settings t;
        t.mode = s.mode; t.rate = s.rate; t.intensity = s.intensity;
        t.age = s.age; t.splice = s.splice; t.echoIn = s.echoIn;
        tape.setParams (t);

        const int m = std::clamp (s.mode, 0, 11);
        revOn.set (m >= 4 ? 1.0f : 0.0f);
        const float ev = std::clamp (s.echoVolume, 0.0f, 10.0f) / 10.0f;
        const float rv = std::clamp (s.reverbVolume, 0.0f, 10.0f) / 10.0f;
        echoGain.set (ev * ev * 1.4f);
        revGain.set (rv * rv * 2.2f);
        outGain.set (dbToGain (s.outputDb));
        dryGain.set (s.dry ? 1.0f : 0.0f);

        if (s.bass != lastBass)     { lastBass = s.bass;     bass.lowShelf (sr, 110.0, 0.6, (s.bass - 5.0f) * 2.4f); }
        if (s.treble != lastTreble) { lastTreble = s.treble; treble.highShelf (sr, 3200.0, 0.6, (s.treble - 5.0f) * 2.4f); }
    }

    /** Mono in, mono out. Any block size. */
    void process (const float* in, float* out, int n)
    {
        const int maxBlock = (int) echoBuf.size();
        for (int o = 0; o < n; o += maxBlock)
            processChunk (in + o, out + o, std::min (maxBlock, n - o));
    }

    /** Peak since the last call, for the input meter and Peak lamp. */
    float takeInputPeak() { const float p = inPeakHold; inPeakHold = 0; return p; }

    TapeMachine tape;

private:
    void processChunk (const float* in, float* out, int n)
    {
        auto* direct = directBuf.data();
        auto* echo = echoBuf.data();
        auto* feed = feedBuf.data();

        float pk = inPeakHold;
        for (int i = 0; i < n; ++i)
        {
            const float x = inputAmp (in[i] * inGain.next());
            direct[i] = x;
            feed[i] = inLP.process (x);       // the tape and record amp are band-limited, the direct path isn't
            pk = std::max (pk, std::abs (x));
        }
        inPeakHold = pk;

        tape.process (feed, echo, n);

        for (int i = 0; i < n; ++i)
        {
            const float eg = echoGain.next();
            const float wet = treble.process (bass.process (echo[i])) * eg;
            const float r = revOn.next();
            float rev = 0;
            if (r > 0.0f) rev = spring.process ((direct[i] + echo[i] * eg) * r) * revGain.next();
            else          { spring.process (0.0f); revGain.next(); }
            out[i] = (direct[i] * dryGain.next() + wet + rev) * outGain.next();
        }
    }

    // Input amp: discrete transistor stage, slightly asymmetric, starts to clip near 0 dBFS.
    // Anti-aliasing (first-order antiderivative) is applied only to the distortion the
    // stage adds, so the clean signal keeps its full bandwidth.
    float inputAmp (float xf)
    {
        const double x = xf, xp = x1;
        x1 = xf;
        const double dd = x - xp;
        double resid;
        if (std::abs (dd) < 1.0e-5) resid = shape (0.5 * (x + xp)) - 0.5 * (x + xp);
        else resid = ((antider (x) - 0.5 * x * x) - (antider (xp) - 0.5 * xp * xp)) / dd;
        return dc.process ((float) (x + resid));
    }
    static constexpr double k = 0.6, b = 0.12;    // clean to about -6 dBFS, breaks up approaching 0 dBFS and beyond
    static double shape (double x)
    {
        const double tb = std::tanh (b);
        return (std::tanh (k * x + b) - tb) / (k * (1.0 - tb * tb));
    }
    static double antider (double x)
    {
        const double tb = std::tanh (b);
        return (logCosh (k * x + b) / k - tb * x) / (k * (1.0 - tb * tb));
    }

    double sr = 48000.0;
    SpringTank spring;
    Biquad bass, treble, inLP;
    DCBlocker dc;
    Ramp inGain, echoGain, revGain, outGain, dryGain, revOn;
    std::vector<float> echoBuf, directBuf, feedBuf;
    float lastBass = -100, lastTreble = -100, x1 = 0, inPeakHold = 0;
};

} // namespace vc
