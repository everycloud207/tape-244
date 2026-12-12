#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

//==============================================================================
/** Draws the different hardware knobs (by the slider's "knob" property),
    jewel power lamps, LEDs and the square push buttons. */
class RackLookAndFeel : public juce::LookAndFeel_V4
{
public:
    RackLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h,
                           float pos, float startAngle, float endAngle, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool highlighted, bool down) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
};

//==============================================================================
/** Needle meter with a VU scale. */
class VUMeter : public juce::Component
{
public:
    VUMeter (juce::Colour face, juce::String caption) : faceColour (face), label (std::move (caption)) {}
    void setLevel (float vuDb);   // 0 = 0 VU
    void paint (juce::Graphics&) override;

private:
    static float vuToPos (float db);
    juce::Colour faceColour;
    juce::String label;
    float shown = 0.0f;
};

/** Row of LEDs for gain reduction. */
class LedLadder : public juce::Component
{
public:
    void setGR (float db) { if (std::abs (db - gr) > 0.05f) { gr = db; repaint(); } }
    void paint (juce::Graphics&) override;
private:
    float gr = 0;
};

/** A group of radio push-buttons bound to a choice parameter. */
class ChoiceButtons : public juce::Component
{
public:
    ChoiceButtons (juce::RangedAudioParameter&, juce::StringArray labels, bool vertical,
                   juce::Colour off, juce::Colour on, juce::Colour textOff, juce::Colour textOn);
    void resized() override;

private:
    juce::OwnedArray<juce::TextButton> buttons;
    juce::ParameterAttachment attachment;
    bool vertical;
};

/** Shows which playback heads the echo mode uses. */
class HeadsDisplay : public juce::Component
{
public:
    explicit HeadsDisplay (std::atomic<float>& modeParam) : mode (modeParam) {}
    void paint (juce::Graphics&) override;
    int lastMode = -1;
    std::atomic<float>& mode;
};

//==============================================================================
/** One rack module: face plate, name, power lamp. */
class ModulePanel : public juce::Component
{
public:
    struct Style
    {
        juce::Colour face, faceDark, text, accent;
        juce::String name, caption;
        bool brushed = false;
    };

    ModulePanel (Style s, juce::AudioProcessorValueTreeState&, const char* powerParam);
    void paint (juce::Graphics&) override;
    void resized() override;

    Style style;

private:
    juce::ToggleButton power;
    juce::AudioProcessorValueTreeState::ButtonAttachment powerAttachment;
};

//==============================================================================
class VocalChainEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit VocalChainEditor (VocalChainProcessor&);
    ~VocalChainEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int designW = 1200, designH = 720;

private:
    void timerCallback() override;

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    Knob& addKnob (juce::Component& parent, const char* paramId, const juce::String& name,
                   const juce::String& style, juce::Colour cap, juce::Colour textColour,
                   int cx, int cy, int diameter);

    VocalChainProcessor& processor;
    RackLookAndFeel lnf;

    struct Rack : juce::Component
    {
        std::function<void (juce::Graphics&)> painter;
        void paint (juce::Graphics& g) override { if (painter) painter (g); }
    };
    void paintRack (juce::Graphics&);

    Rack rack;   // laid out at design size, scaled to the window
    std::vector<std::unique_ptr<ModulePanel>> panels;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<std::unique_ptr<juce::Component>> extras;

    VUMeter* fetMeter = nullptr;
    VUMeter* optoMeter = nullptr;
    LedLadder* deEssLeds = nullptr;
    HeadsDisplay* heads = nullptr;
    juce::ToggleButton listenButton { "LISTEN" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> listenAttachment;

    juce::ComboBox presetBox;
    float outL = 0, outR = 0;
    juce::Rectangle<int> outMeterArea { 960, 18, 220, 34 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalChainEditor)
};
