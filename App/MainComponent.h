#pragma once

#include "Widgets.h"

class ChannelStrip : public juce::Component
{
public:
    ChannelStrip (PortaEngine&, int number);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh (int numDeviceInputs);

private:
    PortaEngine& engine;
    int num;
    SlideSwitch inputSwitch;
    juce::ComboBox interfaceInput;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> interfaceAttachment;
    Knob trim, highFreq, highGain, lowFreq, lowGain, auxLevel, auxPan, pan;
    SlideSwitch auxSwitch;
    LED overload { Look::ledRed };
    Fader fader;
    int lastNumInputs = -1;
};

class MainComponent : public juce::Component,
                      public juce::MenuBarModel,
                      private juce::Timer
{
public:
    MainComponent();
    ~MainComponent() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

    // menus
    juce::StringArray getMenuBarNames() override;
    juce::PopupMenu getMenuForIndex (int, const juce::String&) override;
    void menuItemSelected (int itemId, int) override;

    void requestQuit (std::function<void()> quit);   // asks about unsaved tape first
    void saveSettings();

private:
    void timerCallback() override;
    void showAudioSettings();
    void newCassette (double minutes, const juce::String& name);
    void confirmDiscard (const juce::String& action, std::function<void()> then);
    void openProject();
    void saveProject (bool saveAs);
    void exportTracks();
    void toggleMixdown();
    void section (juce::Graphics&, const juce::String& title, juce::Rectangle<int> area);

    PortaLookAndFeel lnf;
    juce::AudioDeviceManager deviceManager;
    std::unique_ptr<juce::PropertiesFile> settings;
    PortaEngine engine;

    std::array<std::unique_ptr<VUMeter>, 4> meters;
    std::array<std::unique_ptr<ChannelStrip>, 4> strips;

    CassetteView cassetteView;
    CounterDisplay counter;
    juce::TextButton resetButton { "RESET" }, zeroButton { "ZERO RTN" };
    juce::ComboBox stockBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> stockAttachment;

    juce::TextButton rewButton { "REW" }, ffButton { "F FWD" }, stopButton { "STOP" },
                     playButton { "PLAY" }, recButton { "RECORD" }, pauseButton { "PAUSE" };
    LED playLed { Look::ledGreen }, recLed { Look::ledRed }, pauseLed { Look::ledGreen }, zeroLed { Look::ledGreen };

    Knob pitch;
    SlideSwitch dbxSwitch, recModeSwitch, bussLSwitch, bussRSwitch;
    LED fourChLed { Look::ledRed };

    std::array<std::unique_ptr<Knob>, 4> cueLevel, cuePan;
    SlideSwitch monitorSwitch;
    Knob bussMonitor, phones, auxReceive, wear, wowFlutter;
    Fader master;
    LED masterOverL { Look::ledRed }, masterOverR { Look::ledRed };
    juce::TextButton mixdownButton { "MIXDOWN REC" }, revealMixdowns { "Show mixdowns" };
    LED mixdownLed { Look::ledRed };

    juce::File currentProject;
    juce::File lastMixdown;
    std::unique_ptr<juce::FileChooser> chooser;
    int blink = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
