// Universe Echo developer tool.
//   UniverseEchoTool render <outDir>        - runs a synthetic vocal through every preset, prints levels/CPU, writes WAVs
//   UniverseEchoTool shot <file.png> [preset] - draws the editor to a PNG

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"


using namespace juce;

// Rough sung-vowel stand-in: glottal-ish saw with vibrato through three formants,
// phrase envelopes, and noisy "s" bursts for the de-esser.
static AudioBuffer<float> makeVocal (double sr, double seconds)
{
    const int n = (int) (sr * seconds);
    AudioBuffer<float> b (1, n);
    auto* x = b.getWritePointer (0);
    vc::Biquad f1, f2, f3, sHP;
    f1.peak (sr, 700, 4, 18); f2.peak (sr, 1200, 5, 14); f3.peak (sr, 2600, 6, 12);
    sHP.highPass (sr, 5000, 0.7);
    vc::Noise noise;
    double ph = 0;
    const float notes[] = { 220.0f, 246.9f, 261.6f, 293.7f, 329.6f, 293.7f, 261.6f, 196.0f };
    for (int i = 0; i < n; ++i)
    {
        const double t = i / sr;
        const int phrase = (int) (t / 1.5);
        const double tp = std::fmod (t, 1.5);
        const float f0 = notes[phrase % 8] * (float) (1.0 + 0.012 * std::sin (2 * vc::pi * 5.5 * t));
        ph += f0 / sr; if (ph > 1) ph -= 1;
        float v = (float) (2 * ph - 1);
        v = f3.process (f2.process (f1.process (v))) * 0.08f;
        // phrase dynamics: some loud belts, some soft lines
        const float level = (phrase % 3 == 2) ? 1.0f : 0.25f;
        const float env = (float) (std::min (1.0, tp / 0.05) * std::max (0.0, std::min (1.0, (1.2 - tp) / 0.1)));
        float s = 0;
        if (tp > 1.2 && tp < 1.32) s = sHP.process (noise.next()) * 0.35f;   // "s"
        x[i] = v * env * level + s;
    }
    return b;
}

static int render (const File& outDir)
{
    outDir.createDirectory();
    const double sr = 48000.0;
    const int block = 256;
    auto vocal = makeVocal (sr, 12.0);
    WavAudioFormat wav;

    auto writeWav = [&] (const AudioBuffer<float>& buf, const String& name)
    {
        auto file = outDir.getChildFile (name);
        file.deleteFile();
        std::unique_ptr<OutputStream> os (file.createOutputStream());
        if (auto* w = wav.createWriterFor (os.get(), sr, (unsigned) buf.getNumChannels(), 24, {}, 0))
        {
            os.release();
            std::unique_ptr<AudioFormatWriter> writer (w);
            writer->writeFromAudioSampleBuffer (buf, 0, buf.getNumSamples());
        }
    };

    writeWav (vocal, "00_dry.wav");
    const float inRms = Decibels::gainToDecibels (vocal.getRMSLevel (0, 0, vocal.getNumSamples()));
    std::printf ("dry: rms %.1f dBFS peak %.1f dBFS\n", inRms, Decibels::gainToDecibels (vocal.getMagnitude (0, vocal.getNumSamples())));

    UniverseEchoProcessor proc;
    for (int pIdx = 0; pIdx < proc.getNumPrograms(); ++pIdx)
    {
        proc.setPlayConfigDetails (1, 2, sr, block);
        proc.setCurrentProgram (pIdx);
        proc.prepareToPlay (sr, block);

        AudioBuffer<float> out (2, vocal.getNumSamples());
        AudioBuffer<float> io (2, block);
        MidiBuffer midi;
        const auto t0 = Time::getHighResolutionTicks();
        for (int pos = 0; pos < vocal.getNumSamples(); pos += block)
        {
            const int m = jmin (block, vocal.getNumSamples() - pos);
            AudioBuffer<float> view (io.getArrayOfWritePointers(), 2, m);
            view.clear();
            view.copyFrom (0, 0, vocal, 0, pos, m);
            view.copyFrom (1, 0, vocal, 0, pos, m);
            proc.processBlock (view, midi);
            out.copyFrom (0, pos, view, 0, 0, m);
            out.copyFrom (1, pos, view, 1, 0, m);
        }
        const double secs = Time::highResolutionTicksToSeconds (Time::getHighResolutionTicks() - t0);

        bool finite = true;
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < out.getNumSamples(); ++i)
                if (! std::isfinite (out.getSample (c, i))) finite = false;

        const float rms = Decibels::gainToDecibels (out.getRMSLevel (0, 0, out.getNumSamples()));
        const float pk  = Decibels::gainToDecibels (out.getMagnitude (0, out.getNumSamples()));
        std::printf ("%-24s rms %6.1f dBFS (%+5.1f)  peak %6.1f dBFS  cpu %.2f%%  finite %d\n",
                     proc.getProgramName (pIdx).toRawUTF8(), rms, rms - inRms, pk, 100.0 * secs / 12.0, finite);
        writeWav (out, String (pIdx + 1).paddedLeft ('0', 2) + "_" + File::createLegalFileName (proc.getProgramName (pIdx)).replace (" ", "_") + ".wav");
    }
    return 0;
}

static int shot (const File& png, int preset)
{
    UniverseEchoProcessor proc;
    proc.setPlayConfigDetails (1, 2, 48000.0, 256);
    proc.setCurrentProgram (preset);
    proc.prepareToPlay (48000.0, 256);
    std::unique_ptr<AudioProcessorEditor> ed (proc.createEditor());
    auto* ue = dynamic_cast<UniverseEchoEditor*> (ed.get());
    if (std::getenv ("UE_LID") != nullptr) ue->setLidOpen (true);
    ed->setSize (UniverseEchoEditor::designW, ue->designH());
    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
    png.deleteFile();
    FileOutputStream os (png);
    PNGImageFormat().writeImageToStream (img, os);
    std::printf ("wrote %s\n", png.getFullPathName().toRawUTF8());
    return 0;
}

static int probe()
{
    const double sr = 48000.0;
    auto vocal = makeVocal (sr, 6.0);
    UniverseEchoProcessor proc;
    proc.setPlayConfigDetails (1, 2, sr, 256);
    auto set = [&] (const char* id, float v) { auto* r = proc.apvts.getParameter (id); r->setValueNotifyingHost (r->convertTo0to1 (v)); };
    set (PID::echoVol, 0); set (PID::revVol, 0);
    proc.prepareToPlay (sr, 256);
    std::printf ("numIn %d numOut %d dry %.2f input %.2f\n", proc.getTotalNumInputChannels(), proc.getTotalNumOutputChannels(),
                 proc.apvts.getRawParameterValue (PID::dry)->load(), proc.apvts.getRawParameterValue (PID::input)->load());
    AudioBuffer<float> io (2, 256); MidiBuffer midi; double a = 0, b = 0;
    for (int pos = 0; pos + 256 <= vocal.getNumSamples(); pos += 256)
    {
        io.clear(); io.copyFrom (0, 0, vocal, 0, pos, 256); io.copyFrom (1, 0, vocal, 0, pos, 256);
        proc.processBlock (io, midi);
        for (int i = 0; i < 256; ++i) { a += vocal.getSample (0, pos + i) * vocal.getSample (0, pos + i); b += io.getSample (0, i) * io.getSample (0, i); }
    }
    std::printf ("dry-only through plugin: %+.2f dB\n", 10.0 * std::log10 (b / a));

    for (int variant = 0; variant < 3; ++variant)
    {
        vc::UniverseEchoEngine e; e.prepare (sr, 256);
        vc::UniverseEchoEngine::Settings st; st.echoVolume = 0; st.reverbVolume = 0;
        if (variant == 1) st.input = 2.5f;
        e.setParams (st); e.reset();
        AudioBuffer<float> copy (vocal); auto* x = copy.getWritePointer (0);
        if (variant == 2) for (int i = 0; i < copy.getNumSamples(); ++i) x[i] *= 0.25f;
        std::vector<float> outv ((size_t) copy.getNumSamples());
        e.process (x, outv.data(), copy.getNumSamples());
        double aa = 0, bb = 0;
        for (int i = 0; i < copy.getNumSamples(); ++i) { aa += x[i] * x[i]; bb += outv[(size_t) i] * outv[(size_t) i]; }
        std::printf ("engine direct, variant %d: %+.2f dB\n", variant, 10.0 * std::log10 (bb / aa));
    }
    return 0;
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    if (argc >= 2 && String (argv[1]) == "probe") return probe();
    if (argc >= 3 && String (argv[1]) == "render") return render (File::getCurrentWorkingDirectory().getChildFile (argv[2]));
    if (argc >= 3 && String (argv[1]) == "shot")   return shot (File::getCurrentWorkingDirectory().getChildFile (argv[2]), argc > 3 ? atoi (argv[3]) : 0);
    std::printf ("usage: UniverseEchoTool render <dir> | shot <file.png> [preset]\n");
    return 1;
}
