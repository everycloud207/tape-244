#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"

namespace Look
{
    const juce::Colour body      { 0xff3a3a3c };   // dark grey moulded case
    const juce::Colour bodyDark  { 0xff2a2a2c };
    const juce::Colour panel     { 0xff222224 };
    const juce::Colour silk      { 0xffe8e4d8 };   // panel printing
    const juce::Colour silkDim   { 0xff9d998e };
    const juce::Colour accent    { 0xffe0702b };
    const juce::Colour slot      { 0xff0e0e0f };
    const juce::Colour silver    { 0xffd6d6d2 };
    const juce::Colour silverDk  { 0xff7a7a76 };
    const juce::Colour ledRed    { 0xffff3b2f };
    const juce::Colour ledGreen  { 0xff47e26a };
    const juce::Colour vfd       { 0xff6dffc6 };   // fluorescent counter green

    // knob cap colours, colour-coded by section like the hardware
    const juce::Colour capGrey   { 0xff9a9a96 };
    const juce::Colour capBlue   { 0xff4f7fb5 };
    const juce::Colour capOrange { 0xffd8742e };
    const juce::Colour capGreen  { 0xff5c9a5a };
    const juce::Colour capRed    { 0xffc2413a };
    const juce::Colour capCream  { 0xffe6dcc0 };
}

// ----------------------------------------------------------------------------
class PortaLookAndFeel : public juce::LookAndFeel_V4
{
public:
    PortaLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int, int, int, int, float, float, float,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return juce::FontOptions (13.0f, juce::Font::bold); }
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return juce::FontOptions (12.0f); }
};

// ----------------------------------------------------------------------------
// N-position slide switch bound to a choice/bool parameter
class SlideSwitch : public juce::Component
{
public:
    SlideSwitch (juce::RangedAudioParameter& param, juce::StringArray labels, bool vertical = false);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    int getIndex() const { return index; }

private:
    juce::StringArray labels;
    bool vertical;
    int index = 0;
    juce::ParameterAttachment attachment;
    juce::Rectangle<float> slotBounds() const;
};

// ----------------------------------------------------------------------------
class LED : public juce::Component
{
public:
    explicit LED (juce::Colour c) : colour (c) {}
    void setOn (bool on) { if (on != state) { state = on; repaint(); } }
    void paint (juce::Graphics&) override;
private:
    juce::Colour colour;
    bool state = false;
};

// ----------------------------------------------------------------------------
class VUMeter : public juce::Component
{
public:
    VUMeter (int number) : num (number) {}
    void setLevel (float rms, bool showingInput);
    void paint (juce::Graphics&) override;
private:
    int num;
    float needleDb = -20.0f;
    bool input = false;
};

// ----------------------------------------------------------------------------
class CounterDisplay : public juce::Component
{
public:
    void setTime (double secondsFromZero, double absoluteSeconds);
    void paint (juce::Graphics&) override;
private:
    int count = 0;
    juce::String clock { "0:00" };
};

// ----------------------------------------------------------------------------
class CassetteView : public juce::Component
{
public:
    void update (double speed, double positionFraction, const juce::String& label, bool recording);
    void paint (juce::Graphics&) override;
private:
    float angle = 0.0f;
    double fraction = 0.0;
    juce::String stockName;
    bool rec = false;
};

// ----------------------------------------------------------------------------
// Knob with a printed label underneath
class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState&, const juce::String& paramId, const juce::String& label,
          juce::Colour cap, bool centreDetent = false);
    void resized() override;
    void paint (juce::Graphics&) override;
    juce::Slider slider;
private:
    juce::String text;
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;
};

class Fader : public juce::Component
{
public:
    Fader (juce::AudioProcessorValueTreeState&, const juce::String& paramId, const juce::String& label);
    void resized() override;
    void paint (juce::Graphics&) override;
    juce::Slider slider;
private:
    juce::String text;
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;
};
