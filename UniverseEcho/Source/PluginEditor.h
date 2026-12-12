#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

class EchoLookAndFeel : public juce::LookAndFeel_V4
{
public:
    EchoLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
};

/** Input level meter. */
class InputMeter : public juce::Component
{
public:
    void setLevel (float vu);
    void paint (juce::Graphics&) override;
private:
    float shown = -20.0f;
};

/** Chrome bat-handle toggle switch with labels above and below. */
class LeverSwitch : public juce::ToggleButton
{
public:
    LeverSwitch (juce::String up, juce::String down) : upText (std::move (up)), downText (std::move (down)) {}
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
    juce::Colour textOn { 0xfff4f1e8 }, textOff { 0xff9db09c };
private:
    juce::String upText, downText;
};

/** Top view of the tape transport: loop, erase/record/playback heads, capstan. */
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

    static constexpr int designW = 1200, frontH = 470, lidH = 290;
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
    Unit front;
    bool lidOpen = false;
    juce::TextButton lidButton { "OPEN LID" };

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };
    Knob& addKnob (const char* id, const juce::String& name, const juce::String& style, int cx, int cy, int d, bool textBox = true);

    UniverseEchoProcessor& processor;
    EchoLookAndFeel lnf;
    Unit unit;
    TapeTransport transport;
    InputMeter meter;
    std::vector<std::unique_ptr<Knob>> knobs;
    Knob* modeKnob = nullptr;

    LeverSwitch echoSwitch { "ECHO", "NORMAL" }, spliceSwitch { "SPLICE", "OFF" }, drySwitch { "DRY", "OFF" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> echoAtt, spliceAtt, dryAtt;
    juce::OwnedArray<juce::TextButton> tapeButtons;
    std::unique_ptr<juce::ParameterAttachment> tapeAtt;
    juce::ComboBox presetBox;
    float peakLamp = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (UniverseEchoEditor)
};
