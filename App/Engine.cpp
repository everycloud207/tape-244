#include "Engine.h"

using Coeffs = juce::dsp::IIR::Coefficients<float>;
using ArrayCoeffs = juce::dsp::IIR::ArrayCoefficients<float>;

namespace
{
    constexpr float nominal = 0.125f;      // 0 VU (-18 dBFS) everywhere inside the machine
    constexpr int maxBlock = 2048;
    constexpr double windSpeed = 14.0;     // fast wind, roughly a C90 side in under 2 minutes

    enum Scratch { tape0 = 0, post0 = 4, busL = 8, busR, auxL, auxR, retL, retR, mixL, mixR, numScratch };

    void initFilter (juce::dsp::IIR::Filter<float>& f, const std::array<float, 6>& c)
    {
        f.coefficients = new Coeffs (c);
        f.reset();
    }

    double safeHz (double sr, double hz) { return juce::jlimit (10.0, sr * 0.45, hz); }

    std::pair<float, float> panGains (float pan) // -1..1, constant power
    {
        const float a = (pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
        return { std::cos (a), std::sin (a) };
    }
}

// ============================================================================
float Cassette::read (int track, double pos) const
{
    const int i1 = (int) std::floor (pos);
    const float frac = (float) (pos - i1);
    const float y0 = sampleAt (track, i1 - 1), y1 = sampleAt (track, i1),
                y2 = sampleAt (track, i1 + 1), y3 = sampleAt (track, i1 + 2);
    const float c1 = 0.5f * (y2 - y0);
    const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
    const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
    return ((c3 * frac + c2) * frac + c1) * frac + y1;
}

// ============================================================================
void RecordChain::prepare (double sr)
{
    initFilter (preEmph, ArrayCoeffs::makeHighShelf (sr, 1500.0, 0.7f, juce::Decibels::decibelsToGain (8.0f)));
    initFilter (tilt,    ArrayCoeffs::makeHighShelf (sr, safeHz (sr, 5000.0), 0.7f, 1.0f));
    detector.prepare (sr, 12.0f);
    prevValue = writeGain = 0.0f;
}

void RecordChain::setStock (double sr, const TapeStock& s)
{
    *tilt.coefficients = ArrayCoeffs::makeHighShelf (sr, safeHz (sr, 5000.0), 0.7f, juce::Decibels::decibelsToGain (s.biasTiltDb));
    // Tape reaches ~3% distortion at about +6 VU (+ the stock's MOL)
    const float molLevel = nominal * juce::Decibels::decibelsToGain (6.0f + s.molDb);
    k = 0.4f / molLevel;
}

float RecordChain::process (float x, bool dbx)
{
    if (dbx)
    {
        x = preEmph.processSample (x);
        const float level = detector.process (x);
        x *= juce::jmin (40.0f, std::sqrt (nominal / juce::jmax (level, 1.0e-5f)));
    }
    x = tilt.processSample (x);
    return tape::tapeSaturate (k * x) / k;
}

// ============================================================================
void PlaybackChain::prepare (double sr, int seed)
{
    initFilter (hp,     ArrayCoeffs::makeHighPass (sr, 25.0, 0.7f));
    initFilter (bump,   ArrayCoeffs::makePeakFilter (sr, 70.0, 1.2f, 1.0f));
    initFilter (lp1,    ArrayCoeffs::makeLowPass (sr, safeHz (sr, 14000.0), 0.6f));
    initFilter (lp2,    ArrayCoeffs::makeLowPass (sr, safeHz (sr, 18000.0), 0.5f));
    initFilter (deEmph, ArrayCoeffs::makeHighShelf (sr, 1500.0, 0.7f, juce::Decibels::decibelsToGain (-8.0f)));
    detector.prepare (sr, 12.0f);
    hiss.prepare (sr, seed);
    dropoutRandom.setSeed (seed * 31 + 7);
    dropoutGain = dropoutTarget = 1.0f;
    dropoutHold = 0;
}

void PlaybackChain::update (double sr, const TapeStock& s, float wear, double speed)
{
    // halved because dbx decoding doubles any level difference coming off the tape
    sensitivity = juce::Decibels::decibelsToGain (s.sensitivityDb * 0.5f);
    hissLevel = nominal * juce::Decibels::decibelsToGain (s.noiseDb) * (1.0f + wear);

    const double sp = juce::jlimit (0.5, 1.5, speed);   // recorded frequencies shift with playback speed
    const double cutoff = s.hfCutoffHz * sp * (1.0 - 0.45 * wear);
    *bump.coefficients = ArrayCoeffs::makePeakFilter (sr, 70.0 * sp, 1.2f, juce::Decibels::decibelsToGain (s.headBumpDb));
    *lp1.coefficients  = ArrayCoeffs::makeLowPass (sr, safeHz (sr, cutoff), 0.6f);
    *lp2.coefficients  = ArrayCoeffs::makeLowPass (sr, safeHz (sr, cutoff * 2.0), 0.5f);
}

float PlaybackChain::process (float raw, bool dbx, bool moving, float wear, double sr)
{
    float x = raw * sensitivity;

    // dropouts: worn tape loses contact with the head for a moment
    if (moving && wear > 0.0f)
    {
        if (--dropoutHold <= 0)
        {
            if (dropoutTarget < 1.0f || dropoutRandom.nextFloat() > wear * 0.12f)
            {
                dropoutTarget = 1.0f;
                dropoutHold = (int) (sr * 0.05);
            }
            else
            {
                dropoutTarget = juce::Decibels::decibelsToGain (-6.0f - 14.0f * dropoutRandom.nextFloat());
                dropoutHold = (int) (sr * (0.02 + 0.06 * dropoutRandom.nextFloat()));
            }
        }
        dropoutGain += (dropoutTarget - dropoutGain) * 0.01f;
        x *= dropoutGain;
    }

    x = hp.processSample (x);
    x = bump.processSample (x);
    x = lp1.processSample (x);
    x = lp2.processSample (x);

    if (moving)
        x += hissLevel * hiss.next();

    if (dbx)
    {
        const float level = detector.process (x);
        x *= juce::jmin (40.0f, level / nominal);
        x = deEmph.processSample (x);
    }
    return x;
}

// ============================================================================
PortaEngine::PortaEngine()
    : AudioProcessor (BusesProperties()),
      apvts (*this, nullptr, "PORTA", createLayout())
{
    cassette.allocate (48000.0, 15.0, "C60");
    writerThread.startThread();
    prepareDSP (48000.0, 512);
}

PortaEngine::~PortaEngine()
{
    stopMixdown();
    writerThread.stopThread (2000);
}

juce::AudioProcessorValueTreeState::ParameterLayout PortaEngine::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;

    auto addF = [&] (const String& id, const String& name, NormalisableRange<float> r, float def, const String& label = {})
    {
        ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def,
                                                             AudioParameterFloatAttributes().withLabel (label)));
    };
    auto addC = [&] (const String& id, const String& name, StringArray choices, int def)
    {
        ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, choices, def));
    };
    auto freqRange = [] (float lo, float hi, float centre)
    {
        NormalisableRange<float> r (lo, hi, 1.0f);
        r.setSkewForCentre (centre);
        return r;
    };

    for (int n = 1; n <= 4; ++n)
    {
        const String c = "Ch " + String (n) + " ";
        addC (PID::ch (n, "input"), c + "Input", { "Mic/Line", "Off", "Tape" }, 0);
        ps.push_back (std::make_unique<AudioParameterInt> (ParameterID { PID::ch (n, "src"), 1 }, c + "Interface Input", 1, 16, n));
        addF (PID::ch (n, "trim"), c + "Trim", { -10.0f, 40.0f, 0.1f }, 0.0f, "dB");
        addF (PID::ch (n, "lowFreq"),  c + "EQ Low Freq",  freqRange (62.0f, 1500.0f, 300.0f), 250.0f, "Hz");
        addF (PID::ch (n, "lowGain"),  c + "EQ Low Gain",  { -15.0f, 15.0f, 0.1f }, 0.0f, "dB");
        addF (PID::ch (n, "highFreq"), c + "EQ High Freq", freqRange (1000.0f, 8000.0f, 2800.0f), 3000.0f, "Hz");
        addF (PID::ch (n, "highGain"), c + "EQ High Gain", { -15.0f, 15.0f, 0.1f }, 0.0f, "dB");
        addC (PID::ch (n, "auxMode"), c + "Aux", { "Pre", "Off", "Post" }, 1);
        addF (PID::ch (n, "auxLevel"), c + "Aux Level", { 0.0f, 1.0f, 0.001f }, 0.5f);
        addF (PID::ch (n, "auxPan"),   c + "Aux Pan",   { -1.0f, 1.0f, 0.001f }, 0.0f);
        addF (PID::ch (n, "pan"),      c + "Pan",       { -1.0f, 1.0f, 0.001f }, 0.0f);
        addF (PID::ch (n, "fader"),    c + "Fader",     { 0.0f, 1.0f, 0.001f }, 0.75f);

        addF (PID::trk (n, "cueLevel"), "Tape Cue " + String (n) + " Level", { 0.0f, 1.0f, 0.001f }, 0.75f);
        addF (PID::trk (n, "cuePan"),   "Tape Cue " + String (n) + " Pan",   { -1.0f, 1.0f, 0.001f }, 0.0f);
    }

    addF (PID::master,    "Master",       { 0.0f, 1.0f, 0.001f }, 0.75f);
    addF (PID::auxReturn, "Aux Receive",  { 0.0f, 1.0f, 0.001f }, 0.3f);
    addC (PID::monitor,   "Monitor",      { "Remix", "Cue", "Aux" }, 0);
    addF (PID::bussMon,   "Buss Monitor", { 0.0f, 1.0f, 0.001f }, 0.75f);
    addF (PID::phones,    "Phones",       { 0.0f, 1.0f, 0.001f }, 0.75f);
    addC (PID::recMode,   "Record Function", { "Sync", "4-Channel" }, 0);
    addC (PID::bussL,     "Buss L", { "Track 1", "Safe", "Track 3" }, 1);
    addC (PID::bussR,     "Buss R", { "Track 2", "Safe", "Track 4" }, 1);
    ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { PID::dbx, 1 }, "dbx", true));
    addF (PID::pitch,     "Pitch",        { -15.0f, 15.0f, 0.01f }, 0.0f, "%");

    StringArray stockNames;
    for (auto& s : getTapeStocks()) stockNames.add (s.name);
    addC (PID::stock, "Tape", stockNames, 0);

    addF (PID::wear,       "Tape Wear",     { 0.0f, 1.0f, 0.001f }, 0.1f);
    addF (PID::wowFlutter, "Wow & Flutter", { 0.0f, 1.0f, 0.001f }, 0.2f);

    return { ps.begin(), ps.end() };
}

// ============================================================================
void PortaEngine::audioDeviceAboutToStart (juce::AudioIODevice* device)
{
    const auto bs = device->getCurrentBufferSizeSamples();
    roundTripLatency = device->getInputLatencyInSamples() + device->getOutputLatencyInSamples();
    numDeviceInputs = device->getActiveInputChannels().countNumberOfSetBits();

    const juce::ScopedLock sl (tapeLock);
    prepareDSP (device->getCurrentSampleRate(), bs);
}

void PortaEngine::prepareForTest (double sr, int testBlockSize)
{
    const juce::ScopedLock sl (tapeLock);
    prepareDSP (sr, testBlockSize);
}

void PortaEngine::prepareDSP (double sr, int)
{
    deviceRate = sr;
    scratch.setSize (numScratch, maxBlock);
    posBuf.assign (maxBlock, 0.0);
    speedBuf.assign (maxBlock, 0.0);
    movingBuf.assign (maxBlock, 0);

    for (int t = 0; t < 4; ++t)
    {
        rec[(size_t) t].prepare (sr);
        play_[(size_t) t].prepare (sr, 100 + t * 37);
        initFilter (chans[(size_t) t].eqLow,  ArrayCoeffs::makePeakFilter (sr, 250.0, 0.9f, 1.0f));
        initFilter (chans[(size_t) t].eqHigh, ArrayCoeffs::makePeakFilter (sr, 3000.0, 0.9f, 1.0f));
        chans[(size_t) t].lastLowF = chans[(size_t) t].lastHighF = -1.0f;
    }

    auxFx.setSampleRate (sr);
    juce::Reverb::Parameters rp;
    rp.roomSize = 0.55f; rp.damping = 0.55f; rp.wetLevel = 1.0f; rp.dryLevel = 0.0f; rp.width = 0.9f;
    auxFx.setParameters (rp);
    auxFx.reset();

    currentStock = -1;
    lastWear = -1.0f;
    lastSpeed = -1.0;
}

void PortaEngine::updateBlockSettings()
{
    const int stockIdx = juce::jlimit (0, (int) getTapeStocks().size() - 1, (int) p (PID::stock));
    const auto& stock = getTapeStocks()[(size_t) stockIdx];
    const float wear = p (PID::wear);
    const double speed = 1.0 + p (PID::pitch) * 0.01;

    if (stockIdx != currentStock)
        for (auto& r : rec) r.setStock (deviceRate, stock);

    if (stockIdx != currentStock || std::abs (wear - lastWear) > 1.0e-4f || std::abs (speed - lastSpeed) > 1.0e-4)
        for (auto& pc : play_) pc.update (deviceRate, stock, wear, speed);

    currentStock = stockIdx; lastWear = wear; lastSpeed = speed;

    for (int n = 1; n <= 4; ++n)
    {
        auto& c = chans[(size_t) n - 1];
        const float lf = p (PID::ch (n, "lowFreq")), lg = p (PID::ch (n, "lowGain"));
        const float hf = p (PID::ch (n, "highFreq")), hg = p (PID::ch (n, "highGain"));

        if (std::abs (lf - c.lastLowF) > 0.01f || std::abs (lg - c.lastLowG) > 0.01f)
            *c.eqLow.coefficients = ArrayCoeffs::makePeakFilter (deviceRate, safeHz (deviceRate, lf), 0.9f, juce::Decibels::decibelsToGain (lg));
        if (std::abs (hf - c.lastHighF) > 0.01f || std::abs (hg - c.lastHighG) > 0.01f)
            *c.eqHigh.coefficients = ArrayCoeffs::makePeakFilter (deviceRate, safeHz (deviceRate, hf), 0.9f, juce::Decibels::decibelsToGain (hg));

        c.lastLowF = lf; c.lastLowG = lg; c.lastHighF = hf; c.lastHighG = hg;
    }
}

// ============================================================================
bool PortaEngine::isTrackArmed (int t) const
{
    if ((int) p (PID::recMode) == 1) return true;  // 4-Channel record
    const int l = (int) p (PID::bussL), r = (int) p (PID::bussR);
    switch (t)
    {
        case 0: return l == 0;
        case 2: return l == 2;
        case 1: return r == 0;
        case 3: return r == 2;
        default: return false;
    }
}

void PortaEngine::play()
{
    stopAtZero = false;
    if (recording.load()) { recording = false; return; }   // punch out, keep rolling
    paused = false;
    transport = Transport::Playing;
}

void PortaEngine::stop()
{
    recording = false;
    paused = false;
    stopAtZero = false;
    transport = Transport::Stopped;
}

void PortaEngine::record()
{
    bool anyArmed = false;
    for (int t = 0; t < 4; ++t) anyArmed = anyArmed || isTrackArmed (t);
    if (! anyArmed) return;                 // all Safe: nothing to record to
    stopAtZero = false;

    if (transport.load() == Transport::FastForward || transport.load() == Transport::Rewinding)
        transport = Transport::Stopped;

    recording = true;
    if (transport.load() == Transport::Stopped)
    {
        paused = false;
        transport = Transport::Playing;
    }
}

void PortaEngine::pause()
{
    if (transport.load() == Transport::Playing)
        paused = ! paused.load();
}

void PortaEngine::fastForward() { recording = false; paused = false; stopAtZero = false; transport = Transport::FastForward; }
void PortaEngine::rewind()      { recording = false; paused = false; stopAtZero = false; transport = Transport::Rewinding; }

void PortaEngine::zeroReturn()
{
    recording = false;
    paused = false;
    stopAtZero = true;
    transport = position.load() > zeroPoint.load() ? Transport::Rewinding : Transport::FastForward;
}

double PortaEngine::getPositionSeconds() const { return position.load() / cassette.sampleRate; }
double PortaEngine::getZeroSeconds() const     { return zeroPoint.load() / cassette.sampleRate; }
double PortaEngine::getLengthSeconds() const   { return cassette.length / cassette.sampleRate; }

juce::String PortaEngine::getCassetteName() const { return cassette.name; }

void PortaEngine::newCassette (double minutes, const juce::String& name)
{
    stop();
    const juce::ScopedLock sl (tapeLock);
    cassette.allocate (cassette.sampleRate, minutes, name);
    tapeDirty = false;
    position = 0.0;
    zeroPoint = 0.0;
}

// ============================================================================
void PortaEngine::audioDeviceIOCallbackWithContext (const float* const* inputs, int numIn,
                                                    float* const* outputs, int numOut, int numSamples,
                                                    const juce::AudioIODeviceCallbackContext&)
{
    juce::ScopedNoDenormals noDenormals;
    const juce::ScopedTryLock sl (tapeLock);

    if (! sl.isLocked() || cassette.length == 0)
    {
        for (int ch = 0; ch < numOut; ++ch)
            if (outputs[ch] != nullptr) juce::FloatVectorOperations::clear (outputs[ch], numSamples);
        return;
    }

    numDeviceInputs = numIn;
    updateBlockSettings();

    // ---- settings that hold for the whole callback ----
    const bool dbx = p (PID::dbx) > 0.5f;
    const bool fourChannel = (int) p (PID::recMode) == 1;
    const auto monitor = (MonitorMode) (int) p (PID::monitor);
    const float wear = p (PID::wear);
    const float wf = p (PID::wowFlutter);
    const float masterGain = faderToGain (p (PID::master));
    const float auxRet = p (PID::auxReturn);
    const float bussMon = p (PID::bussMon);
    const float phones = faderToGain (p (PID::phones));
    const double pitchFactor = 1.0 + p (PID::pitch) * 0.01;
    const double ratio = cassette.sampleRate / deviceRate;

    std::array<InputMode, 4> inMode;
    std::array<AuxMode, 4> auxMode;
    std::array<int, 4> srcIdx;
    std::array<float, 4> trim, fader, auxLvl, cueLvl;
    std::array<std::pair<float, float>, 4> pan, auxPan, cuePan;
    std::array<bool, 4> armed;
    bool anyTapeChannelInMix = false;

    for (int n = 1; n <= 4; ++n)
    {
        const auto i = (size_t) n - 1;
        inMode[i] = (InputMode) (int) p (PID::ch (n, "input"));
        auxMode[i] = (AuxMode) (int) p (PID::ch (n, "auxMode"));
        srcIdx[i] = (int) p (PID::ch (n, "src")) - 1;
        trim[i] = juce::Decibels::decibelsToGain (p (PID::ch (n, "trim")));
        fader[i] = faderToGain (p (PID::ch (n, "fader")));
        auxLvl[i] = faderToGain (p (PID::ch (n, "auxLevel")));
        cueLvl[i] = faderToGain (p (PID::trk (n, "cueLevel")));
        pan[i] = panGains (p (PID::ch (n, "pan")));
        auxPan[i] = panGains (p (PID::ch (n, "auxPan")));
        cuePan[i] = panGains (p (PID::trk (n, "cuePan")));
        armed[i] = isTrackArmed ((int) i);
        if (inMode[i] == InputMode::Tape && fader[i] > 0.0f) anyTapeChannelInMix = true;
    }

    // Live input reaches us late (interface round trip). When we're recording only live
    // inputs, write that much earlier on the tape so overdubs land in time.
    const int latencyOnTape = anyTapeChannelInMix ? 0 : juce::roundToInt (roundTripLatency * ratio);

    for (int offset = 0; offset < numSamples; offset += maxBlock)
    {
        const int n = juce::jmin (maxBlock, numSamples - offset);
        scratch.clear (0, n);

        // ---------------- transport ----------------
        if (const double s = seekTarget.exchange (-1.0); s >= 0.0)
            position = s;

        double pos = position.load();
        const auto state = transport.load();
        const bool isPaused = paused.load();
        bool isRec = recording.load();
        const double wowInc = juce::MathConstants<double>::twoPi * 0.5 / deviceRate;
        const double wow2Inc = juce::MathConstants<double>::twoPi * 0.21 / deviceRate;
        const double flutInc = juce::MathConstants<double>::twoPi * 9.0 / deviceRate;

        double base = 0.0;
        if (state == Transport::Playing && ! isPaused) base = pitchFactor;
        else if (state == Transport::FastForward)      base = windSpeed;
        else if (state == Transport::Rewinding)        base = -windSpeed;

        Transport newState = state;
        for (int i = 0; i < n; ++i)
        {
            double v = base;
            const bool moving = newState == Transport::Playing && ! isPaused;
            if (moving)
            {
                if (--driftCounter <= 0)
                {
                    driftCounter = (int) (deviceRate * 0.35);
                    driftTarget = wobbleRandom.nextFloat() * 2.0f - 1.0f;
                }
                drift += (driftTarget - drift) * 0.00005f;
                const double wow = (0.7 * std::sin (wowPhase) + 0.3 * std::sin (wowPhase2) + 0.4 * drift) * 0.004 * wf;
                const double flutter = std::sin (flutPhase) * 0.0015 * wf;
                wowPhase += wowInc; wowPhase2 += wow2Inc; flutPhase += flutInc;
                v *= 1.0 + wow + flutter;
            }
            v *= ratio;

            posBuf[(size_t) i] = pos;
            speedBuf[(size_t) i] = v;
            movingBuf[(size_t) i] = moving ? 1 : 0;

            if (newState != Transport::Stopped)
            {
                pos += v;
                const double zero = zeroPoint.load();
                if (stopAtZero.load() && ((v < 0 && pos <= zero) || (v > 0 && pos >= zero)))
                {
                    pos = zero; newState = Transport::Stopped; base = 0.0;
                }
                if (pos <= 0.0)                         { pos = 0.0; newState = Transport::Stopped; base = 0.0; }
                if (pos >= cassette.length - 4)         { pos = cassette.length - 4; newState = Transport::Stopped; base = 0.0; isRec = false; }
            }
        }
        for (auto* ph : { &wowPhase, &wowPhase2, &flutPhase })
            if (*ph > juce::MathConstants<double>::twoPi) *ph = std::fmod (*ph, juce::MathConstants<double>::twoPi);

        position = pos;
        lastBlockSpeed = base;
        if (newState != state)
        {
            transport = newState;
            recording = false;
            stopAtZero = false;
            isRec = false;
        }

        // ---------------- playback heads ----------------
        float* tapeOut[4];
        for (int t = 0; t < 4; ++t) tapeOut[t] = scratch.getWritePointer (tape0 + t);

        for (int i = 0; i < n; ++i)
        {
            const bool moving = movingBuf[(size_t) i] != 0;
            float raw[4] = {};
            if (moving)
                for (int t = 0; t < 4; ++t) raw[t] = cassette.read (t, posBuf[(size_t) i]);

            for (int t = 0; t < 4; ++t)
            {
                // a touch of crosstalk from neighbouring tracks
                float r = raw[t];
                if (t > 0) r += 0.0015f * raw[t - 1];
                if (t < 3) r += 0.0015f * raw[t + 1];

                if (isRec && armed[(size_t) t]) r = 0.0f;   // that head is busy recording
                tapeOut[t][i] = play_[(size_t) t].process (r, dbx, moving, wear, deviceRate);
            }
        }

        // ---------------- mixer channels ----------------
        auto* bL = scratch.getWritePointer (busL);
        auto* bR = scratch.getWritePointer (busR);
        auto* aL = scratch.getWritePointer (auxL);
        auto* aR = scratch.getWritePointer (auxR);

        for (int c = 0; c < 4; ++c)
        {
            const auto ci = (size_t) c;
            auto* post = scratch.getWritePointer (post0 + c);
            if (inMode[ci] == InputMode::Off) continue;

            const float* src = nullptr;
            float gain = 1.0f;
            if (inMode[ci] == InputMode::Tape)
                src = tapeOut[c];
            else if (srcIdx[ci] >= 0 && srcIdx[ci] < numIn && inputs[srcIdx[ci]] != nullptr)
            {
                src = inputs[srcIdx[ci]] + offset;
                gain = trim[ci];
            }
            if (src == nullptr) continue;

            float peak = chanPeakState[ci];
            for (int i = 0; i < n; ++i)
            {
                const float in = src[i] * gain;
                peak = juce::jmax (peak * 0.9995f, std::abs (in));

                float x = chans[ci].eqLow.processSample (in);
                x = chans[ci].eqHigh.processSample (x);
                const float y = x * fader[ci];
                post[i] = y;
                bL[i] += y * pan[ci].first;
                bR[i] += y * pan[ci].second;

                if (auxMode[ci] != AuxMode::Off)
                {
                    const float a = (auxMode[ci] == AuxMode::Pre ? in : y) * auxLvl[ci];
                    aL[i] += a * auxPan[ci].first;
                    aR[i] += a * auxPan[ci].second;
                }
            }
            chanPeakState[ci] = peak;
        }

        // ---------------- aux effect (the "outboard" reverb) ----------------
        auto* rL = scratch.getWritePointer (retL);
        auto* rR = scratch.getWritePointer (retR);
        juce::FloatVectorOperations::copy (rL, aL, n);
        juce::FloatVectorOperations::copy (rR, aR, n);
        auxFx.processStereo (rL, rR, n);

        // ---------------- master, record heads, monitoring ----------------
        auto* mL = scratch.getWritePointer (mixL);
        auto* mR = scratch.getWritePointer (mixR);
        const float vuCoeff = (float) std::exp (-1.0 / (deviceRate * 0.3));
        const float fadeStep = (float) (1.0 / (deviceRate * 0.005));

        for (int i = 0; i < n; ++i)
        {
            const float L = (bL[i] + auxRet * rL[i]) * masterGain;
            const float R = (bR[i] + auxRet * rR[i]) * masterGain;
            mL[i] = L; mR[i] = R;
            masterPeakState[0] = juce::jmax (masterPeakState[0] * 0.9995f, std::abs (L));
            masterPeakState[1] = juce::jmax (masterPeakState[1] * 0.9995f, std::abs (R));

            const double ps = posBuf[(size_t) i];
            const double v = speedBuf[(size_t) i];

            for (int t = 0; t < 4; ++t)
            {
                const auto ti = (size_t) t;
                auto& rc = rec[ti];
                const bool recNow = isRec && armed[ti] && movingBuf[(size_t) i] != 0;

                const float toTape = fourChannel ? scratch.getReadPointer (post0 + t)[i] * masterGain
                                                 : ((t == 0 || t == 2) ? L : R);

                // meter: what's going to tape when this track is routed, otherwise what's coming off it
                const float meterSig = armed[ti] ? toTape : tapeOut[t][i];
                vuState[ti] = vuCoeff * vuState[ti] + (1.0f - vuCoeff) * meterSig * meterSig;

                // record head, with a short fade in/out so punches don't click
                rc.writeGain = recNow ? juce::jmin (1.0f, rc.writeGain + fadeStep)
                                      : juce::jmax (0.0f, rc.writeGain - fadeStep);

                if (rc.writeGain > 0.0f && v > 0.0)
                {
                    const float enc = rc.process (toTape, dbx);
                    const int first = (int) std::ceil (ps);
                    for (int k = first; k < ps + v; ++k)
                    {
                        const float frac = (float) ((k - ps) / v);
                        const float val = rc.prevValue + (enc - rc.prevValue) * frac;
                        const int idx = k - latencyOnTape;
                        const float old = cassette.sampleAt (t, idx);
                        cassette.write (t, idx, old + (val - old) * rc.writeGain);
                    }
                    rc.prevValue = enc;
                    tapeDirty = true;
                }
                else
                {
                    rc.prevValue = 0.0f;
                }
            }

            // monitor
            float monL = 0.0f, monR = 0.0f;
            switch (monitor)
            {
                case MonitorMode::Remix: monL = L; monR = R; break;
                case MonitorMode::Aux:   monL = aL[i]; monR = aR[i]; break;
                case MonitorMode::Cue:
                {
                    for (int t = 0; t < 4; ++t)
                    {
                        if (isRec && armed[(size_t) t]) continue;
                        monL += tapeOut[t][i] * cueLvl[(size_t) t] * cuePan[(size_t) t].first;
                        monR += tapeOut[t][i] * cueLvl[(size_t) t] * cuePan[(size_t) t].second;
                    }
                    monL += L * bussMon;
                    monR += R * bussMon;
                    break;
                }
            }

            if (numOut > 0 && outputs[0] != nullptr) outputs[0][offset + i] = juce::jlimit (-1.0f, 1.0f, monL * phones);
            if (numOut > 1 && outputs[1] != nullptr) outputs[1][offset + i] = juce::jlimit (-1.0f, 1.0f, monR * phones);
            if (numOut > 3)
            {
                if (outputs[2] != nullptr) outputs[2][offset + i] = juce::jlimit (-1.0f, 1.0f, L);   // Line Out
                if (outputs[3] != nullptr) outputs[3][offset + i] = juce::jlimit (-1.0f, 1.0f, R);
            }
        }

        for (int ch = (numOut > 3 ? 4 : 2); ch < numOut; ++ch)
            if (outputs[ch] != nullptr) juce::FloatVectorOperations::clear (outputs[ch] + offset, n);

        // mixdown capture of the master bus
        if (mixdownActive.load())
        {
            const juce::ScopedTryLock wl (writerLock);
            if (wl.isLocked() && mixdownWriter != nullptr)
            {
                const float* chans2[] = { mL, mR };
                mixdownWriter->write (chans2, n);
            }
        }
    }

    for (int t = 0; t < 4; ++t)
    {
        vu[(size_t) t] = std::sqrt (vuState[(size_t) t]);
        meterShowsInput[(size_t) t] = armed[(size_t) t];
        channelPeak[(size_t) t] = chanPeakState[(size_t) t];
    }
    masterPeak[0] = masterPeakState[0];
    masterPeak[1] = masterPeakState[1];
}

// ============================================================================
// Mixdown
// ============================================================================
bool PortaEngine::startMixdown (const juce::File& file)
{
    stopMixdown();
    file.getParentDirectory().createDirectory();
    file.deleteFile();

    std::unique_ptr<juce::OutputStream> out = std::make_unique<juce::FileOutputStream> (file);
    if (static_cast<juce::FileOutputStream*> (out.get())->failedToOpen()) return false;

    juce::WavAudioFormat wav;
    auto options = juce::AudioFormatWriterOptions{}.withSampleRate (deviceRate)
                                                   .withNumChannels (2)
                                                   .withBitsPerSample (24);
    auto writer = wav.createWriterFor (out, options);
    if (writer == nullptr) return false;

    auto threaded = std::make_unique<juce::AudioFormatWriter::ThreadedWriter> (writer.release(), writerThread, 1 << 16);
    {
        const juce::ScopedLock wl (writerLock);
        mixdownWriter = std::move (threaded);
    }
    mixdownActive = true;
    return true;
}

void PortaEngine::stopMixdown()
{
    mixdownActive = false;
    std::unique_ptr<juce::AudioFormatWriter::ThreadedWriter> old;
    {
        const juce::ScopedLock wl (writerLock);
        old = std::move (mixdownWriter);
    }
    old.reset();   // flushes and closes the file
}

// ============================================================================
// Projects: a folder with the four tape tracks as WAVs plus the desk settings
// ============================================================================
juce::Result PortaEngine::saveProject (const juce::File& folder)
{
    stop();
    if (! folder.createDirectory()) return juce::Result::fail ("Couldn't create " + folder.getFullPathName());

    const juce::ScopedLock sl (tapeLock);
    juce::WavAudioFormat wav;

    int lastUsed = 0;
    for (auto h : cassette.highWater) lastUsed = juce::jmax (lastUsed, h);
    const int toWrite = juce::jmin (cassette.length, lastUsed + (int) cassette.sampleRate);

    for (int t = 0; t < 4; ++t)
    {
        auto file = folder.getChildFile ("tape-track-" + juce::String (t + 1) + ".wav");
        file.deleteFile();
        std::unique_ptr<juce::OutputStream> out = std::make_unique<juce::FileOutputStream> (file);
        auto options = juce::AudioFormatWriterOptions{}.withSampleRate (cassette.sampleRate)
                                                       .withNumChannels (1).withBitsPerSample (16);
        auto writer = wav.createWriterFor (out, options);
        if (writer == nullptr) return juce::Result::fail ("Couldn't write " + file.getFileName());

        juce::AudioBuffer<float> buf (1, 65536);
        for (int start = 0; start < toWrite; start += buf.getNumSamples())
        {
            const int len = juce::jmin (buf.getNumSamples(), toWrite - start);
            auto* d = buf.getWritePointer (0);
            for (int i = 0; i < len; ++i) d[i] = cassette.sampleAt (t, start + i);
            writer->writeFromAudioSampleBuffer (buf, 0, len);
        }
    }

    juce::XmlElement root ("Cassette4Project");
    root.setAttribute ("version", 1);
    root.setAttribute ("sampleRate", cassette.sampleRate);
    root.setAttribute ("length", cassette.length);
    root.setAttribute ("cassette", cassette.name);
    root.setAttribute ("zero", zeroPoint.load());
    root.setAttribute ("position", position.load());
    for (int t = 0; t < 4; ++t) root.setAttribute ("highWater" + juce::String (t), cassette.highWater[(size_t) t]);
    if (auto state = apvts.copyState().createXml())
        root.addChildElement (state.release());

    if (! root.writeTo (folder.getChildFile ("project.xml")))
        return juce::Result::fail ("Couldn't write project.xml");

    tapeDirty = false;
    return juce::Result::ok();
}

juce::Result PortaEngine::loadProject (const juce::File& folder)
{
    auto xml = juce::XmlDocument::parse (folder.getChildFile ("project.xml"));
    if (xml == nullptr || ! xml->hasTagName ("Cassette4Project"))
        return juce::Result::fail ("That folder isn't a Cassette 4 project.");

    stop();
    juce::AudioFormatManager fm;
    fm.registerBasicFormats();

    const juce::ScopedLock sl (tapeLock);
    const double sr = xml->getDoubleAttribute ("sampleRate", 48000.0);
    const int len = xml->getIntAttribute ("length", (int) (sr * 900));
    cassette.allocate (sr, len / sr / 60.0, xml->getStringAttribute ("cassette", "C60"));

    for (int t = 0; t < 4; ++t)
    {
        auto file = folder.getChildFile ("tape-track-" + juce::String (t + 1) + ".wav");
        std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (file));
        if (reader == nullptr) continue;

        const int toRead = (int) juce::jmin ((juce::int64) cassette.length, reader->lengthInSamples);
        juce::AudioBuffer<float> buf (1, 65536);
        for (int start = 0; start < toRead; start += buf.getNumSamples())
        {
            const int n = juce::jmin (buf.getNumSamples(), toRead - start);
            reader->read (&buf, 0, n, start, true, false);
            for (int i = 0; i < n; ++i) cassette.write (t, start + i, buf.getSample (0, i));
        }
        cassette.highWater[(size_t) t] = juce::jmin (toRead, xml->getIntAttribute ("highWater" + juce::String (t), toRead));
    }

    zeroPoint = xml->getDoubleAttribute ("zero", 0.0);
    position = juce::jlimit (0.0, (double) cassette.length - 4, xml->getDoubleAttribute ("position", 0.0));

    if (auto* state = xml->getChildByName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*state));

    tapeDirty = false;
    return juce::Result::ok();
}

juce::Result PortaEngine::exportTracks (const juce::File& folder)
{
    stop();
    if (! folder.createDirectory()) return juce::Result::fail ("Couldn't create " + folder.getFullPathName());

    const juce::ScopedLock sl (tapeLock);
    const auto& stock = getTapeStocks()[(size_t) juce::jlimit (0, (int) getTapeStocks().size() - 1, (int) p (PID::stock))];
    const bool dbx = p (PID::dbx) > 0.5f;
    const float wear = p (PID::wear);
    const double sr = cassette.sampleRate;
    juce::WavAudioFormat wav;
    int exported = 0;

    for (int t = 0; t < 4; ++t)
    {
        const int len = cassette.highWater[(size_t) t];
        if (len <= 0) continue;

        PlaybackChain chain;
        chain.prepare (sr, 500 + t);
        chain.update (sr, stock, wear, 1.0);

        auto file = folder.getChildFile ("Track " + juce::String (t + 1) + ".wav");
        file.deleteFile();
        std::unique_ptr<juce::OutputStream> out = std::make_unique<juce::FileOutputStream> (file);
        auto options = juce::AudioFormatWriterOptions{}.withSampleRate (sr).withNumChannels (1).withBitsPerSample (24);
        auto writer = wav.createWriterFor (out, options);
        if (writer == nullptr) return juce::Result::fail ("Couldn't write " + file.getFileName());

        const int total = len + (int) (sr * 0.5);
        juce::AudioBuffer<float> buf (1, 65536);
        for (int start = 0; start < total; start += buf.getNumSamples())
        {
            const int n = juce::jmin (buf.getNumSamples(), total - start);
            auto* d = buf.getWritePointer (0);
            for (int i = 0; i < n; ++i)
                d[i] = chain.process (cassette.sampleAt (t, start + i), dbx, true, wear, sr);
            writer->writeFromAudioSampleBuffer (buf, 0, n);
        }
        ++exported;
    }

    return exported > 0 ? juce::Result::ok() : juce::Result::fail ("There's nothing recorded on the tape yet.");
}
