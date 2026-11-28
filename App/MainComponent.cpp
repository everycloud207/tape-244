#include "MainComponent.h"

using namespace juce;

namespace
{
    enum MenuIds
    {
        newC15 = 1, newC30, newC46, newC60, newC90,
        openProj = 20, saveProj, saveProjAs, exportStems, mixdownToggle, revealMix,
        audioSettings = 40, shortcuts = 50
    };

    constexpr int stripW = 150, stripX0 = 18, rx = 640;

    File mixdownFolder()
    {
        return File::getSpecialLocation (File::userMusicDirectory).getChildFile ("Cassette 4").getChildFile ("Mixdowns");
    }

    void showMessage (const String& title, const String& text)
    {
        AlertWindow::showAsync (MessageBoxOptions().withIconType (MessageBoxIconType::InfoIcon)
                                    .withTitle (title).withMessage (text).withButton ("OK"), nullptr);
    }
}

// ============================================================================
ChannelStrip::ChannelStrip (PortaEngine& e, int n)
    : engine (e), num (n),
      inputSwitch (*e.apvts.getParameter (PID::ch (n, "input")), { "MIC/LINE", "OFF", "TAPE" }),
      trim     (e.apvts, PID::ch (n, "trim"),     "TRIM",  Look::capGrey),
      highFreq (e.apvts, PID::ch (n, "highFreq"), "FREQ",  Look::capBlue),
      highGain (e.apvts, PID::ch (n, "highGain"), "HIGH",  Look::capBlue, true),
      lowFreq  (e.apvts, PID::ch (n, "lowFreq"),  "FREQ",  Look::capOrange),
      lowGain  (e.apvts, PID::ch (n, "lowGain"),  "LOW",   Look::capOrange, true),
      auxLevel (e.apvts, PID::ch (n, "auxLevel"), "AUX",   Look::capGreen),
      auxPan   (e.apvts, PID::ch (n, "auxPan"),   "A.PAN", Look::capGreen, true),
      pan      (e.apvts, PID::ch (n, "pan"),      "PAN",   Look::capRed, true),
      auxSwitch (*e.apvts.getParameter (PID::ch (n, "auxMode")), { "PRE", "OFF", "POST" }),
      fader (e.apvts, PID::ch (n, "fader"), String (n))
{
    for (int i = 1; i <= 16; ++i) interfaceInput.addItem ("Interface in " + String (i), i);
    interfaceAttachment = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (e.apvts, PID::ch (n, "src"), interfaceInput);
    interfaceInput.setTooltip ("Which input on your audio interface feeds this channel in MIC/LINE");

    for (Component* c : std::initializer_list<Component*> { &inputSwitch, &interfaceInput, &trim, &highFreq, &highGain, &lowFreq, &lowGain,
                                                            &auxSwitch, &auxLevel, &auxPan, &pan, &overload, &fader })
        addAndMakeVisible (c);
}

void ChannelStrip::refresh (int numDeviceInputs)
{
    overload.setOn (engine.channelPeak[(size_t) num - 1].load() > 0.7f);   // ~ -3 dBFS after trim

    if (numDeviceInputs != lastNumInputs)
    {
        lastNumInputs = numDeviceInputs;
        for (int i = 1; i <= 16; ++i)
            interfaceInput.setItemEnabled (i, i <= juce::jmax (1, numDeviceInputs));
    }
}

void ChannelStrip::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (3.0f, 0.0f);
    g.setColour (Look::bodyDark);
    g.fillRoundedRectangle (b, 6.0f);

    g.setColour (Look::silkDim);
    g.setFont (FontOptions (9.0f, Font::bold));
    g.drawText ("INPUT", 0, 2, getWidth(), 12, Justification::centred);
    g.drawText ("EQ", 0, 172, getWidth(), 12, Justification::centred);
    g.drawText ("AUX SEND", 0, 324, getWidth(), 12, Justification::centred);
    g.drawText ("OL", 112, 108, 30, 10, Justification::centred);

    g.setColour (Look::silkDim.withAlpha (0.3f));
    for (int y : { 168, 320, 438 })
        g.drawHorizontalLine (y, 12.0f, (float) getWidth() - 12.0f);
}

void ChannelStrip::resized()
{
    const int w = getWidth();
    inputSwitch.setBounds (8, 16, w - 16, 40);
    interfaceInput.setBounds (12, 60, w - 24, 22);
    trim.setBounds (w / 2 - 32, 86, 64, 78);
    overload.setBounds (118, 118, 18, 18);

    highFreq.setBounds (12, 184, 62, 68);
    highGain.setBounds (w - 74, 184, 62, 68);
    lowFreq.setBounds (12, 250, 62, 68);
    lowGain.setBounds (w - 74, 250, 62, 68);

    auxSwitch.setBounds (12, 338, w - 24, 38);
    auxLevel.setBounds (16, 374, 56, 62);
    auxPan.setBounds (w - 72, 374, 56, 62);

    pan.setBounds (w / 2 - 28, 440, 56, 64);
    fader.setBounds (w / 2 - 34, 506, 68, getHeight() - 510);
}

// ============================================================================
MainComponent::MainComponent()
    : pitch (engine.apvts, PID::pitch, "PITCH", Look::capCream, true),
      dbxSwitch (*engine.apvts.getParameter (PID::dbx), { "OFF", "ON" }),
      recModeSwitch (*engine.apvts.getParameter (PID::recMode), { "SYNC", "4 CH" }),
      bussLSwitch (*engine.apvts.getParameter (PID::bussL), { "1", "SAFE", "3" }),
      bussRSwitch (*engine.apvts.getParameter (PID::bussR), { "2", "SAFE", "4" }),
      monitorSwitch (*engine.apvts.getParameter (PID::monitor), { "REMIX", "CUE", "AUX" }),
      bussMonitor (engine.apvts, PID::bussMon, "BUSS MON", Look::capGrey),
      phones (engine.apvts, PID::phones, "PHONES", Look::capGrey),
      auxReceive (engine.apvts, PID::auxReturn, "AUX RCV", Look::capGreen),
      wear (engine.apvts, PID::wear, "TAPE WEAR", Look::capCream),
      wowFlutter (engine.apvts, PID::wowFlutter, "WOW/FLUT", Look::capCream),
      master (engine.apvts, PID::master, "MASTER")
{
    setLookAndFeel (&lnf);
    LookAndFeel::setDefaultLookAndFeel (&lnf);

    // ---- settings + audio device ----
    PropertiesFile::Options opts;
    opts.applicationName = "Cassette 4 Studio";
    opts.filenameSuffix = ".settings";
    opts.osxLibrarySubFolder = "Application Support";
    opts.folderName = "Cassette 4 Studio";
    settings = std::make_unique<PropertiesFile> (opts);

    auto savedDevice = settings->getXmlValue ("audioDevice");
    deviceManager.initialise (16, 4, savedDevice.get(), true);

    // First launch: ask for a small buffer so playing through the desk feels immediate
    if (savedDevice == nullptr)
    {
        auto setup = deviceManager.getAudioDeviceSetup();
        setup.bufferSize = 128;
        deviceManager.setAudioDeviceSetup (setup, true);
    }
    deviceManager.addAudioCallback (&engine);

    // ---- meters and strips ----
    for (int i = 0; i < 4; ++i)
    {
        meters[(size_t) i] = std::make_unique<VUMeter> (i + 1);
        addAndMakeVisible (*meters[(size_t) i]);
        strips[(size_t) i] = std::make_unique<ChannelStrip> (engine, i + 1);
        addAndMakeVisible (*strips[(size_t) i]);

        cueLevel[(size_t) i] = std::make_unique<Knob> (engine.apvts, PID::trk (i + 1, "cueLevel"), "CUE " + String (i + 1), Look::capGrey);
        cuePan[(size_t) i]   = std::make_unique<Knob> (engine.apvts, PID::trk (i + 1, "cuePan"), "PAN", Look::capRed, true);
        addAndMakeVisible (*cueLevel[(size_t) i]);
        addAndMakeVisible (*cuePan[(size_t) i]);
    }

    // ---- deck ----
    addAndMakeVisible (cassetteView);
    addAndMakeVisible (counter);
    addAndMakeVisible (resetButton);
    addAndMakeVisible (zeroButton);
    addAndMakeVisible (zeroLed);
    resetButton.onClick = [this] { engine.resetCounter(); };
    zeroButton.onClick  = [this] { engine.zeroReturn(); };

    for (auto& s : getTapeStocks()) stockBox.addItem (String (s.name) + "   -   " + s.type, stockBox.getNumItems() + 1);
    stockAttachment = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (engine.apvts, PID::stock, stockBox);
    addAndMakeVisible (stockBox);

    for (auto* b : { &rewButton, &ffButton, &stopButton, &playButton, &recButton, &pauseButton })
        addAndMakeVisible (b);
    rewButton.onClick   = [this] { engine.rewind(); };
    ffButton.onClick    = [this] { engine.fastForward(); };
    stopButton.onClick  = [this] { engine.stop(); };
    playButton.onClick  = [this] { engine.play(); };
    recButton.onClick   = [this] { engine.record(); };
    pauseButton.onClick = [this] { engine.pause(); };
    for (auto* l : { &playLed, &recLed, &pauseLed, &fourChLed, &masterOverL, &masterOverR, &mixdownLed })
        addAndMakeVisible (l);

    for (Component* c : std::initializer_list<Component*> { &pitch, &dbxSwitch, &recModeSwitch, &bussLSwitch, &bussRSwitch,
                                                            &monitorSwitch, &bussMonitor, &phones, &auxReceive,
                                                            &wear, &wowFlutter, &master, &mixdownButton, &revealMixdowns })
        addAndMakeVisible (c);

    mixdownButton.onClick = [this] { toggleMixdown(); };
    revealMixdowns.onClick = [] { mixdownFolder().createDirectory(); mixdownFolder().revealToUser(); };

    setWantsKeyboardFocus (true);
    setSize (1260, 820);
    startTimerHz (30);
}

MainComponent::~MainComponent()
{
    stopTimer();
    engine.stopMixdown();
    deviceManager.removeAudioCallback (&engine);
    saveSettings();
    LookAndFeel::setDefaultLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void MainComponent::saveSettings()
{
    if (auto xml = deviceManager.createStateXml())
        settings->setValue ("audioDevice", xml.get());
    settings->saveIfNeeded();
}

// ============================================================================
void MainComponent::timerCallback()
{
    ++blink;
    const int nIn = engine.getNumDeviceInputs();
    for (int i = 0; i < 4; ++i)
    {
        meters[(size_t) i]->setLevel (engine.vu[(size_t) i].load(), engine.meterShowsInput[(size_t) i].load());
        strips[(size_t) i]->refresh (nIn);
    }

    const double pos = engine.getPositionSeconds();
    counter.setTime (pos - engine.getZeroSeconds(), pos);
    cassetteView.update (engine.getTransportSpeed(), pos / juce::jmax (1.0, engine.getLengthSeconds()),
                         getTapeStocks()[(size_t) juce::jlimit (0, 8, stockBox.getSelectedItemIndex())].name, engine.isRecording());

    const auto t = engine.getTransport();
    playLed.setOn (t == PortaEngine::Transport::Playing && ! engine.isPaused());
    pauseLed.setOn (engine.isPaused() && (blink / 8) % 2 == 0);
    recLed.setOn (engine.isRecording());
    zeroLed.setOn (std::abs (pos - engine.getZeroSeconds()) < 0.05);
    fourChLed.setOn (recModeSwitch.getIndex() == 1);
    masterOverL.setOn (engine.masterPeak[0].load() > 0.125f * 3.16f);   // +10 over nominal
    masterOverR.setOn (engine.masterPeak[1].load() > 0.125f * 3.16f);
    mixdownLed.setOn (engine.isMixingDown() && (blink / 10) % 2 == 0);
}

// ============================================================================
void MainComponent::section (Graphics& g, const String& title, Rectangle<int> area)
{
    g.setColour (Look::bodyDark);
    g.fillRoundedRectangle (area.toFloat(), 6.0f);
    g.setColour (Look::silkDim);
    g.setFont (FontOptions (10.0f, Font::bold));
    g.drawText (title, area.getX() + 10, area.getY() + 4, area.getWidth() - 20, 14, Justification::centredLeft);
}

void MainComponent::paint (Graphics& g)
{
    g.fillAll (Look::body);

    // top silver trim + name plate
    g.setGradientFill (ColourGradient (Look::silver, 0, 0, Look::silverDk, (float) getWidth(), 0, false));
    g.fillRect (0, 0, getWidth(), 4);

    section (g, "TAPE DECK", { rx, 12, 604, 222 });
    section (g, "RECORD FUNCTION", { rx, 244, 604, 104 });
    section (g, "TAPE CUE", { rx, 358, 292, 150 });
    section (g, "MONITOR", { rx + 302, 358, 302, 150 });
    section (g, "AUX / SERVICE / MIXDOWN", { rx, 518, 440, 290 });
    section (g, "MASTER", { rx + 450, 518, 154, 290 });

    g.setColour (Look::silk);
    g.setFont (FontOptions (11.0f, Font::bold));
    g.drawText ("dbx NR",  rx + 96, 262, 90, 14, Justification::centred);
    g.drawText ("MODE",    rx + 206, 262, 120, 14, Justification::centred);
    g.drawText ("BUSS L",  rx + 346, 262, 120, 14, Justification::centred);
    g.drawText ("BUSS R",  rx + 476, 262, 120, 14, Justification::centred);

    g.setColour (Look::silkDim);
    g.setFont (FontOptions (10.0f));
    g.drawText ("TAPE", rx + 332, 120, 60, 12, Justification::centredLeft);
    g.drawFittedText ("Space play/stop    R record / punch in    P pause    Z zero return    , rewind    . fast forward",
                      rx + 16, 770, 420, 30, Justification::centredLeft, 2);

    // name plate
    g.setColour (Look::silk);
    g.setFont (FontOptions (22.0f, Font::bold));
    g.drawText ("CASSETTE 4 STUDIO", rx + 16, 690, 420, 26, Justification::centredLeft);
    g.setColour (Look::accent);
    g.setFont (FontOptions (11.0f, Font::bold));
    g.drawText ("4 TRACK  /  4 CHANNEL  /  dbx  /  3 3/4 IPS   -   " + engine.getCassetteName(), rx + 16, 716, 420, 14, Justification::centredLeft);
    if (currentProject.exists())
    {
        g.setColour (Look::silkDim);
        g.drawText (currentProject.getFileNameWithoutExtension(), rx + 16, 734, 420, 14, Justification::centredLeft);
    }
}

void MainComponent::resized()
{
    for (int i = 0; i < 4; ++i)
    {
        const int x = stripX0 + i * stripW;
        meters[(size_t) i]->setBounds (x + 4, 12, stripW - 8, 100);
        strips[(size_t) i]->setBounds (x, 118, stripW, getHeight() - 128);
    }

    // deck
    cassetteView.setBounds (rx + 14, 30, 300, 128);
    counter.setBounds (rx + 330, 30, 200, 48);
    resetButton.setBounds (rx + 330, 84, 90, 28);
    zeroButton.setBounds (rx + 426, 84, 90, 28);
    zeroLed.setBounds (rx + 520, 90, 16, 16);
    stockBox.setBounds (rx + 330, 132, 260, 26);

    TextButton* row[] = { &rewButton, &ffButton, &stopButton, &playButton, &recButton, &pauseButton };
    for (int i = 0; i < 6; ++i)
        row[i]->setBounds (rx + 14 + i * 97, 172, 90, 50);
    playLed.setBounds (playButton.getRight() - 18, playButton.getY() + 3, 14, 14);
    recLed.setBounds (recButton.getRight() - 18, recButton.getY() + 3, 14, 14);
    pauseLed.setBounds (pauseButton.getRight() - 18, pauseButton.getY() + 3, 14, 14);

    // record function row
    pitch.setBounds (rx + 14, 256, 76, 88);
    dbxSwitch.setBounds (rx + 106, 282, 70, 40);
    recModeSwitch.setBounds (rx + 216, 282, 100, 40);
    fourChLed.setBounds (rx + 318, 286, 16, 16);
    bussLSwitch.setBounds (rx + 346, 282, 120, 40);
    bussRSwitch.setBounds (rx + 476, 282, 120, 40);

    // tape cue
    for (int i = 0; i < 4; ++i)
    {
        cueLevel[(size_t) i]->setBounds (rx + 10 + i * 70, 376, 62, 64);
        cuePan[(size_t) i]->setBounds (rx + 16 + i * 70, 440, 50, 62);
    }

    // monitor
    monitorSwitch.setBounds (rx + 316, 384, 150, 40);
    bussMonitor.setBounds (rx + 470, 372, 64, 76);
    phones.setBounds (rx + 534, 372, 64, 76);

    // aux / service / mixdown
    auxReceive.setBounds (rx + 14, 538, 72, 84);
    wear.setBounds (rx + 120, 538, 72, 84);
    wowFlutter.setBounds (rx + 196, 538, 72, 84);
    mixdownButton.setBounds (rx + 290, 548, 136, 40);
    mixdownLed.setBounds (rx + 400, 530, 16, 16);
    revealMixdowns.setBounds (rx + 290, 596, 136, 26);

    // master
    masterOverL.setBounds (rx + 492, 530, 16, 16);
    masterOverR.setBounds (rx + 546, 530, 16, 16);
    master.setBounds (rx + 490, 550, 76, 250);
}

bool MainComponent::keyPressed (const KeyPress& key)
{
    const auto c = key.getTextCharacter();
    if (key == KeyPress::spaceKey)
    {
        if (engine.getTransport() == PortaEngine::Transport::Stopped) engine.play();
        else engine.stop();
        return true;
    }
    if (c == 'r' || c == 'R') { engine.record(); return true; }
    if (c == 'p' || c == 'P') { engine.pause(); return true; }
    if (c == 'z' || c == 'Z') { engine.zeroReturn(); return true; }
    if (c == ',') { engine.rewind(); return true; }
    if (c == '.') { engine.fastForward(); return true; }
    if (key == KeyPress::escapeKey) { engine.stop(); return true; }
    return false;
}

// ============================================================================
StringArray MainComponent::getMenuBarNames() { return { "File", "Settings", "Help" }; }

PopupMenu MainComponent::getMenuForIndex (int index, const String&)
{
    PopupMenu m;
    if (index == 0)
    {
        PopupMenu fresh;
        fresh.addItem (newC15, "C15  (3:45 at 3 3/4 ips)");
        fresh.addItem (newC30, "C30  (7:30)");
        fresh.addItem (newC46, "C46  (11:30)");
        fresh.addItem (newC60, "C60  (15:00)");
        fresh.addItem (newC90, "C90  (22:30)");
        m.addSubMenu ("New Blank Cassette", fresh);
        m.addSeparator();
        m.addItem (openProj, "Open Project...");
        m.addItem (saveProj, "Save Project");
        m.addItem (saveProjAs, "Save Project As...");
        m.addSeparator();
        m.addItem (exportStems, "Export Tracks as WAV...");
        m.addItem (mixdownToggle, engine.isMixingDown() ? "Stop Mixdown Recording" : "Start Mixdown Recording");
        m.addItem (revealMix, "Show Mixdowns Folder");
    }
    else if (index == 1)
    {
        m.addItem (audioSettings, "Audio Settings...");
    }
    else
    {
        m.addItem (shortcuts, "Keyboard Shortcuts");
    }
    return m;
}

void MainComponent::menuItemSelected (int id, int)
{
    switch (id)
    {
        case newC15: newCassette (3.75, "C15"); break;
        case newC30: newCassette (7.5, "C30"); break;
        case newC46: newCassette (11.5, "C46"); break;
        case newC60: newCassette (15.0, "C60"); break;
        case newC90: newCassette (22.5, "C90"); break;
        case openProj: openProject(); break;
        case saveProj: saveProject (false); break;
        case saveProjAs: saveProject (true); break;
        case exportStems: exportTracks(); break;
        case mixdownToggle: toggleMixdown(); break;
        case revealMix: mixdownFolder().createDirectory(); mixdownFolder().revealToUser(); break;
        case audioSettings: showAudioSettings(); break;
        case shortcuts:
            showMessage ("Keyboard shortcuts",
                         "Space - play / stop\nR - record (or punch in while playing)\nPLAY while recording - punch out\n"
                         "P - pause\nZ - zero return\n, - rewind\n. - fast forward\nEsc - stop");
            break;
        default: break;
    }
}

// ============================================================================
void MainComponent::showAudioSettings()
{
    auto* selector = new AudioDeviceSelectorComponent (deviceManager, 1, 16, 2, 4, false, false, true, false);
    selector->setSize (520, 460);

    DialogWindow::LaunchOptions o;
    o.content.setOwned (selector);
    o.dialogTitle = "Audio Settings";
    o.dialogBackgroundColour = Look::panel;
    o.escapeKeyTriggersCloseButton = true;
    o.useNativeTitleBar = true;
    o.resizable = false;
    o.launchAsync();
}

void MainComponent::confirmDiscard (const String& action, std::function<void()> then)
{
    if (! engine.tapeDirty.load()) { then(); return; }

    AlertWindow::showAsync (MessageBoxOptions().withIconType (MessageBoxIconType::WarningIcon)
                                .withTitle ("Unsaved tape")
                                .withMessage ("You've recorded since the last save. " + action + " anyway?")
                                .withButton (action).withButton ("Cancel"),
                            [then] (int result) { if (result == 1) then(); });
}

void MainComponent::requestQuit (std::function<void()> quit)
{
    confirmDiscard ("Quit", std::move (quit));
}

void MainComponent::newCassette (double minutes, const String& name)
{
    confirmDiscard ("Load a blank tape", [this, minutes, name]
    {
        engine.newCassette (minutes, name);
        currentProject = File();
        repaint();
    });
}

void MainComponent::openProject()
{
    confirmDiscard ("Open another project", [this]
    {
        chooser = std::make_unique<FileChooser> ("Open a Cassette 4 project folder",
                                                 File::getSpecialLocation (File::userMusicDirectory).getChildFile ("Cassette 4"));
        chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectDirectories,
                              [this] (const FileChooser& fc)
        {
            const auto folder = fc.getResult();
            if (folder == File()) return;
            const auto result = engine.loadProject (folder);
            if (result.failed()) { showMessage ("Couldn't open project", result.getErrorMessage()); return; }
            currentProject = folder;
            repaint();
        });
    });
}

void MainComponent::saveProject (bool saveAs)
{
    if (! saveAs && currentProject.exists())
    {
        const auto result = engine.saveProject (currentProject);
        if (result.failed()) showMessage ("Couldn't save", result.getErrorMessage());
        return;
    }

    auto base = File::getSpecialLocation (File::userMusicDirectory).getChildFile ("Cassette 4");
    base.createDirectory();
    chooser = std::make_unique<FileChooser> ("Save project as", base.getChildFile ("New Song.cassette4"), "*.cassette4");
    chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::warnAboutOverwriting,
                          [this] (const FileChooser& fc)
    {
        auto f = fc.getResult();
        if (f == File()) return;
        if (f.getFileExtension() != ".cassette4") f = f.withFileExtension (".cassette4");
        if (f.existsAsFile()) f.deleteFile();
        const auto result = engine.saveProject (f);
        if (result.failed()) { showMessage ("Couldn't save", result.getErrorMessage()); return; }
        currentProject = f;
        repaint();
    });
}

void MainComponent::exportTracks()
{
    const auto name = currentProject.exists() ? currentProject.getFileNameWithoutExtension() : String ("Untitled");
    chooser = std::make_unique<FileChooser> ("Choose where to export the four tracks",
                                             File::getSpecialLocation (File::userMusicDirectory));
    chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectDirectories,
                          [this, name] (const FileChooser& fc)
    {
        const auto folder = fc.getResult();
        if (folder == File()) return;
        const auto dest = folder.getChildFile (name + " - tracks");
        const auto result = engine.exportTracks (dest);
        if (result.failed()) { showMessage ("Export", result.getErrorMessage()); return; }
        dest.revealToUser();
    });
}

void MainComponent::toggleMixdown()
{
    if (engine.isMixingDown())
    {
        engine.stopMixdown();
        mixdownButton.setToggleState (false, dontSendNotification);
        if (lastMixdown.existsAsFile()) lastMixdown.revealToUser();
        return;
    }

    lastMixdown = mixdownFolder().getChildFile ("Mixdown " + Time::getCurrentTime().formatted ("%Y-%m-%d %H-%M-%S") + ".wav");
    if (engine.startMixdown (lastMixdown))
        mixdownButton.setToggleState (true, dontSendNotification);
    else
        showMessage ("Mixdown", "Couldn't create " + lastMixdown.getFullPathName());
}
