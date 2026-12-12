#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

class EchoLookAndFeel : public juce::LookAndFeel_V4
{
public:
    EchoLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    juce::Font getSliderPopupFont (juce::Slider&) override;
};

/** The small dark VU meter with its green scale. */
class InputMeter : public juce::Component
{
public:
    void setLevel (float vu);
    void paint (juce::Graphics&) override;
private:
    float shown = -20.0f;
};

/** Chrome bat-handle toggle (power, splice, dry). */
class LeverSwitch : public juce::ToggleButton
{
public:
    LeverSwitch (juce::String up, juce::String down) : upText (std::move (up)), downText (std::move (down)) {}
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
    juce::Colour textColour { 0xfff2efe6 };
private:
    juce::String upText, downText;
};

/** Horizontal slide switch (Echo/Normal in the instrument jack box). On = left. */
class SlideSwitch : public juce::ToggleButton
{
public:
    SlideSwitch (juce::String left, juce::String right) : leftText (std::move (left)), rightText (std::move (right)) {}
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
private:
    juce::String leftText, rightText;
};

/** Top view of the tape transport under the lid. */
class TapeTransport : public juce::Component
{
public:
    explicit TapeTransport (UniverseEchoProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void tick();
private:
    UniverseEchoProcessor& proc;
    double lastPos = 0;
    float capstanAngle = 0;
    int lastMode = -1;
};

class UniverseEchoEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit UniverseEchoEditor (UniverseEchoProcessor&);
    ~UniverseEchoEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int designW = 1200, frontH = 600, lidH = 300;
    int designH() const { return frontH + (lidOpen ? lidH : 0); }
    void setLidOpen (bool open);

private:
    void timerCallback() override;
    void paintFront (juce::Graphics&);

    struct Unit : juce::Component
    {
        std::function<void (juce::Graphics&)> painter;
        void paint (juce::Graphics& g) override { if (painter) painter (g); }
    };

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };
    Knob& addKnob (const char* id, const juce::String& name, int cx, int cy, int d);

    UniverseEchoProcessor& processor;
    EchoLookAndFeel lnf;
    Unit unit, front;
    TapeTransport transport;
    InputMeter meter;
    std::vector<std::unique_ptr<Knob>> knobs;
    Knob* modeKnob = nullptr;
    bool lidOpen = false;

    SlideSwitch echoSwitch { "ECHO", "NORMAL" };
    LeverSwitch powerSwitch { "ON", "OFF" }, spliceSwitch { "SPLICE", "OFF" }, drySwitch { "DRY", "OFF" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> echoAtt, powerAtt, spliceAtt, dryAtt;
    juce::TextButton lidButton { "OPEN LID" };
    juce::ComboBox presetBox;
    float peakLamp = 0;
    bool powered = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (UniverseEchoEditor)
};
