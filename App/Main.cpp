#include "MainComponent.h"

class Cassette4App : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override    { return "Cassette 4 Studio"; }
    const juce::String getApplicationVersion() override { return "0.1.0"; }
    bool moreThanOneInstanceAllowed() override          { return false; }

    void initialise (const juce::String&) override
    {
        window = std::make_unique<MainWindow>();
    }

    void shutdown() override
    {
        #if JUCE_MAC
        juce::MenuBarModel::setMacMainMenu (nullptr);
        #endif
        window = nullptr;
    }

    void systemRequestedQuit() override
    {
        if (window != nullptr)
            window->content->requestQuit ([] { juce::JUCEApplication::getInstance()->quit(); });
        else
            quit();
    }

private:
    struct MainWindow : public juce::DocumentWindow
    {
        MainWindow()
            : DocumentWindow ("Cassette 4 Studio", juce::Colour (0xff3a3a3c), DocumentWindow::allButtons)
        {
            content = new MainComponent();
            setUsingNativeTitleBar (true);
            setContentOwned (content, true);
            setResizable (false, false);

           #if JUCE_MAC
            juce::MenuBarModel::setMacMainMenu (content);
           #else
            setMenuBar (content);
           #endif

            centreWithSize (getWidth(), getHeight());
            setVisible (true);
            content->grabKeyboardFocus();
        }

        void closeButtonPressed() override
        {
            juce::JUCEApplication::getInstance()->systemRequestedQuit();
        }

        MainComponent* content = nullptr;
    };

    std::unique_ptr<MainWindow> window;
};

START_JUCE_APPLICATION (Cassette4App)
