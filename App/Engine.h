#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "../Source/TapeDSP.h"
#include "TapeStocks.h"

// ============================================================================
// Parameter IDs
// ============================================================================
namespace PID
{
    inline juce::String ch (int n, const char* what) { return "ch" + juce::String (n) + "_" + what; }
    inline juce::String trk (int n, const char* what) { return "trk" + juce::String (n) + "_" + what; }

    inline constexpr auto master     = "master";
    inline constexpr auto auxReturn  = "auxReturn";
    inline constexpr auto monitor    = "monitor";
    inline constexpr auto bussMon    = "bussMonitor";
    inline constexpr auto phones     = "phones";
    inline constexpr auto recMode    = "recMode";
    inline constexpr auto bussL      = "bussL";
    inline constexpr auto bussR      = "bussR";
    inline constexpr auto dbx        = "dbx";
    inline constexpr auto pitch      = "pitch";
    inline constexpr auto stock      = "stock";
    inline constexpr auto wear       = "wear";
    inline constexpr auto wowFlutter = "wowFlutter";
}

enum class InputMode { MicLine = 0, Off = 1, Tape = 2 };
enum class AuxMode   { Pre = 0, Off = 1, Post = 2 };
enum class MonitorMode { Remix = 0, Cue = 1, Aux = 2 };

// fader position (0..1) to gain. 0.75 = unity, top = +10 dB
inline float faderToGain (float pos)
{
    if (pos <= 0.001f) return 0.0f;
    const float dB = pos >= 0.25f ? (pos - 0.75f) * 40.0f
                                  : -20.0f - (0.25f - pos) * 160.0f;   // falls to -60 dB at the bottom
    return juce::Decibels::decibelsToGain (dB, -100.0f);
}

// ============================================================================
// The cassette: 4 tracks of "magnetisation", stored as 16-bit like a real
// medium with finite resolution (still far quieter than the hiss)
// ============================================================================
struct Cassette
{
    static constexpr int numTracks = 4;

    double sampleRate = 48000.0;
    int length = 0;                                  // in samples
    juce::String name { "C60" };
    std::array<std::vector<juce::int16>, numTracks> tracks;
    std::array<int, numTracks> highWater {};         // furthest point recorded on each track

    void allocate (double sr, double minutes, const juce::String& cassetteName)
    {
        sampleRate = sr;
        length = (int) (sr * minutes * 60.0);
        name = cassetteName;
        for (auto& t : tracks) t.assign ((size_t) length, 0);
        highWater.fill (0);
    }

    float read (int track, double pos) const;
    void write (int track, int index, float value)
    {
        if (index < 0 || index >= length) return;
        tracks[(size_t) track][(size_t) index] = (juce::int16) juce::jlimit (-32767, 32767, juce::roundToInt (value * 32767.0f));
        highWater[(size_t) track] = juce::jmax (highWater[(size_t) track], index);
    }
    float sampleAt (int track, int index) const
    {
        if (index < 0 || index >= length) return 0.0f;
        return (float) tracks[(size_t) track][(size_t) index] * (1.0f / 32767.0f);
    }
};

// Signal chain from the record head onto the tape (per track)
struct RecordChain
{
    juce::dsp::IIR::Filter<float> preEmph, tilt;
    tape::RmsDetector detector;
    float k = 1.6f;          // saturation scaling for the current stock
    float prevValue = 0.0f;  // last encoded value, used to interpolate writes at off-speed
    float writeGain = 0.0f;  // erase/record fade for clickless punch in/out

    void prepare (double sr);
    void setStock (double sr, const TapeStock&);
    float process (float x, bool dbx);
};

// Signal chain from the playback head through dbx decode (per track)
struct PlaybackChain
{
    juce::dsp::IIR::Filter<float> hp, bump, lp1, lp2, deEmph;
    tape::RmsDetector detector;
    tape::HissGenerator hiss;
    juce::Random dropoutRandom;
    float dropoutGain = 1.0f, dropoutTarget = 1.0f;
    int dropoutHold = 0;

    float sensitivity = 1.0f, hissLevel = 0.0f;

    void prepare (double sr, int seed);
    void update (double sr, const TapeStock&, float wear, double speed);
    float process (float raw, bool dbx, bool moving, float wear, double sr);
};

// Per-channel mixer state that lives on the audio thread
struct ChannelDSP
{
    juce::dsp::IIR::Filter<float> eqLow, eqHigh;
    float lastLowF = -1, lastLowG = -100, lastHighF = -1, lastHighG = -100;
};

// ============================================================================
class PortaEngine : public juce::AudioProcessor,
                    public juce::AudioIODeviceCallback
{
public:
    PortaEngine();
    ~PortaEngine() override;

    juce::AudioProcessorValueTreeState apvts;

    // ---- transport (called from the UI) ----
    enum class Transport { Stopped, Playing, FastForward, Rewinding };

    void play();
    void stop();
    void record();          // from stop: record+play. while playing: punch in
    void pause();
    void fastForward();
    void rewind();
    void resetCounter()   { zeroPoint.store (position.load()); }
    void zeroReturn();

    Transport getTransport() const { return transport.load(); }
    bool isRecording() const { return recording.load(); }
    bool isPaused() const { return paused.load(); }
    double getPositionSeconds() const;
    double getZeroSeconds() const;
    double getLengthSeconds() const;
    bool isTrackArmed (int track) const;          // routed to by the record function switches
    bool isTrackRecording (int track) const { return recording.load() && isTrackArmed (track); }

    // ---- cassette ----
    void newCassette (double minutes, const juce::String& name);
    juce::String getCassetteName() const;
    juce::Result saveProject (const juce::File& folder);
    juce::Result loadProject (const juce::File& folder);
    juce::Result exportTracks (const juce::File& folder);
    std::atomic<bool> tapeDirty { false };   // recorded since last save
    double getTransportSpeed() const { return lastBlockSpeed.load(); }   // for the reels

    // ---- mixdown (records the master bus to a WAV while you play) ----
    bool startMixdown (const juce::File& file);
    void stopMixdown();
    bool isMixingDown() const { return mixdownActive.load(); }

    // ---- metering for the UI ----
    std::array<std::atomic<float>, 4> vu {};           // VU level per meter (linear rms)
    std::array<std::atomic<bool>, 4> meterShowsInput {};
    std::array<std::atomic<float>, 4> channelPeak {};  // for the trim overload LEDs
    std::array<std::atomic<float>, 2> masterPeak {};
    int getNumDeviceInputs() const { return numDeviceInputs.load(); }

    // ---- AudioIODeviceCallback ----
    void audioDeviceIOCallbackWithContext (const float* const* inputs, int numIn,
                                           float* const* outputs, int numOut, int numSamples,
                                           const juce::AudioIODeviceCallbackContext&) override;
    void audioDeviceAboutToStart (juce::AudioIODevice*) override;
    void audioDeviceStopped() override {}

    // ---- AudioProcessor boilerplate (we drive ourselves from the device callback) ----
    const juce::String getName() const override { return "Cassette 4 Studio"; }
    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
    double getTailLengthSeconds() const override { return 0.0; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override {}
    void setStateInformation (const void*, int) override {}

    // Offline-test hooks
    void prepareForTest (double sr, int testBlockSize);
    Cassette& getCassetteForTest() { return cassette; }
    void setLatencyForTest (int samples) { roundTripLatency = samples; }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float p (const juce::String& id) const { return apvts.getRawParameterValue (id)->load(); }
    void prepareDSP (double sr, int blockSize);
    void updateBlockSettings();

    // tape & transport
    Cassette cassette;
    juce::CriticalSection tapeLock;
    std::atomic<Transport> transport { Transport::Stopped };
    std::atomic<bool> recording { false }, paused { false };
    std::atomic<double> position { 0.0 }, zeroPoint { 0.0 };
    std::atomic<double> seekTarget { -1.0 };
    std::atomic<bool> stopAtZero { false };
    std::atomic<double> lastBlockSpeed { 0.0 };

    double deviceRate = 48000.0;
    int roundTripLatency = 0;
    std::atomic<int> numDeviceInputs { 0 };

    // transport wobble
    double wowPhase = 0, wowPhase2 = 0, flutPhase = 0;
    float drift = 0, driftTarget = 0;
    int driftCounter = 0;
    juce::Random wobbleRandom;

    // DSP
    std::array<RecordChain, 4> rec;
    std::array<PlaybackChain, 4> play_;
    std::array<ChannelDSP, 4> chans;
    juce::Reverb auxFx;
    int currentStock = -1;
    float lastWear = -1.0f;
    double lastSpeed = -1.0;

    std::array<float, 4> vuState {}, chanPeakState {};
    std::array<float, 2> masterPeakState {};

    // scratch buffers (allocated in prepare)
    juce::AudioBuffer<float> scratch;   // see enum in the .cpp
    std::vector<double> posBuf, speedBuf;
    std::vector<char> movingBuf;

    // mixdown writer
    juce::TimeSliceThread writerThread { "Mixdown writer" };
    std::unique_ptr<juce::AudioFormatWriter::ThreadedWriter> mixdownWriter;
    juce::CriticalSection writerLock;
    std::atomic<bool> mixdownActive { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PortaEngine)
};
