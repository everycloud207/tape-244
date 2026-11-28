#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

class CassetteLookAndFeel : public juce::LookAndFeel_V4
{
public:
    CassetteLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float startAngle, float endAngle, juce::Slider&) override;

    void drawToggleButton (juce::Graphics&, juce::ToggleButton&,
                           bool highlighted, bool down) override;

    juce::Label* createSliderTextBox (juce::Slider&) override;
};

class CassetteEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit CassetteEditor (CassetteProcessor&);
    ~CassetteEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void drawCassette (juce::Graphics&, juce::Rectangle<float> area);

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    Knob& addKnob (const char* paramId, const juce::String& name);

    CassetteProcessor& processor;
    CassetteLookAndFeel lnf;

    std::vector<std::unique_ptr<Knob>> channelKnobs, tapeKnobs, outKnobs;
    juce::ToggleButton dbxButton { "dbx" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> dbxAttachment;

    juce::Rectangle<float> cassetteArea;
    float reelAngle = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CassetteEditor)
};
