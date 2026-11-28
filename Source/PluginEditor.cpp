#include "PluginEditor.h"

namespace Palette
{
    const juce::Colour panelTop    { 0xff2b2a28 };
    const juce::Colour panelBottom { 0xff1c1b1a };
    const juce::Colour cream       { 0xffe9e0c9 };
    const juce::Colour creamDim    { 0xffa39b88 };
    const juce::Colour accent      { 0xffe0702b };
    const juce::Colour knobRing    { 0xff121110 };
    const juce::Colour silverLight { 0xffd9d9d6 };
    const juce::Colour silverDark  { 0xff7c7c78 };
    const juce::Colour ledOn       { 0xffff3b2f };
}

//==============================================================================
CassetteLookAndFeel::CassetteLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, Palette::creamDim);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, Palette::cream);
}

void CassetteLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                            float sliderPos, float startAngle, float endAngle, juce::Slider&)
{
    using namespace juce;

    auto bounds = Rectangle<int> (x, y, width, height).toFloat().reduced (4.0f);
    const float radius = jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = startAngle + sliderPos * (endAngle - startAngle);

    // track
    Path track;
    track.addCentredArc (centre.x, centre.y, radius - 2.0f, radius - 2.0f, 0.0f, startAngle, endAngle, true);
    g.setColour (Palette::knobRing);
    g.strokePath (track, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));

    // value arc
    Path arc;
    arc.addCentredArc (centre.x, centre.y, radius - 2.0f, radius - 2.0f, 0.0f, startAngle, angle, true);
    g.setColour (Palette::accent);
    g.strokePath (arc, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));

    // knob skirt
    const float bodyR = radius * 0.74f;
    g.setColour (Palette::knobRing);
    g.fillEllipse (Rectangle<float> (bodyR * 2.0f, bodyR * 2.0f).withCentre (centre));

    // knob cap: brushed silver
    const float capR = bodyR * 0.82f;
    ColourGradient cap (Palette::silverLight, centre.x - capR * 0.6f, centre.y - capR * 0.6f,
                        Palette::silverDark,  centre.x + capR * 0.7f, centre.y + capR * 0.8f, true);
    g.setGradientFill (cap);
    g.fillEllipse (Rectangle<float> (capR * 2.0f, capR * 2.0f).withCentre (centre));

    // pointer
    Path pointer;
    pointer.addRoundedRectangle (-1.5f, -capR, 3.0f, capR * 0.55f, 1.5f);
    g.setColour (Palette::knobRing);
    g.fillPath (pointer, AffineTransform::rotation (angle).translated (centre));
}

void CassetteLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool)
{
    using namespace juce;

    auto r = b.getLocalBounds().toFloat().reduced (6.0f);
    const bool on = b.getToggleState();

    // LED
    auto led = Rectangle<float> (12.0f, 12.0f).withCentre ({ r.getCentreX(), r.getY() + 10.0f });
    if (on)
    {
        g.setColour (Palette::ledOn.withAlpha (0.35f));
        g.fillEllipse (led.expanded (5.0f));
    }
    g.setColour (on ? Palette::ledOn : Palette::ledOn.darker (2.5f));
    g.fillEllipse (led);

    // switch body
    auto sw = Rectangle<float> (46.0f, 26.0f).withCentre ({ r.getCentreX(), r.getY() + 44.0f });
    g.setColour (Palette::knobRing);
    g.fillRoundedRectangle (sw, 4.0f);
    auto lever = sw.reduced (3.0f).withWidth (sw.getWidth() * 0.5f - 3.0f);
    if (on) lever = lever.withX (sw.getCentreX());
    g.setColour (highlighted ? Palette::silverLight : Palette::silverLight.darker (0.15f));
    g.fillRoundedRectangle (lever, 3.0f);

    g.setColour (Palette::cream);
    g.setFont (FontOptions (13.0f, Font::bold));
    g.drawText ("dbx NR", r.withTop (sw.getBottom() + 6.0f).withHeight (18.0f), Justification::centred);
    g.setColour (Palette::creamDim);
    g.setFont (FontOptions (11.0f));
    g.drawText (on ? "ON" : "OFF", r.withTop (sw.getBottom() + 24.0f).withHeight (16.0f), Justification::centred);
}

juce::Label* CassetteLookAndFeel::createSliderTextBox (juce::Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (juce::FontOptions (11.5f));
    l->setColour (juce::Label::textColourId, Palette::creamDim);
    l->setColour (juce::Label::outlineWhenEditingColourId, Palette::accent);
    return l;
}

//==============================================================================
CassetteEditor::CassetteEditor (CassetteProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&lnf);

    auto add = [this] (std::vector<std::unique_ptr<Knob>>& group, const char* id, const char* name)
    {
        group.push_back (std::make_unique<Knob>());
        auto& k = *group.back();
        k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 16);
        k.slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                                      juce::MathConstants<float>::pi * 2.8f, true);
        k.label.setText (name, juce::dontSendNotification);
        k.label.setJustificationType (juce::Justification::centred);
        k.label.setFont (juce::FontOptions (12.5f, juce::Font::bold));
        addAndMakeVisible (k.slider);
        addAndMakeVisible (k.label);
        k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, id, k.slider);
    };

    add (channelKnobs, ParamIDs::input,   "INPUT");
    add (channelKnobs, ParamIDs::low,     "LOW");
    add (channelKnobs, ParamIDs::mid,     "MID");
    add (channelKnobs, ParamIDs::midFreq, "FREQ");
    add (channelKnobs, ParamIDs::high,    "HIGH");

    add (tapeKnobs, ParamIDs::age,     "AGE");
    add (tapeKnobs, ParamIDs::wow,     "WOW");
    add (tapeKnobs, ParamIDs::flutter, "FLUTTER");
    add (tapeKnobs, ParamIDs::hiss,    "HISS");

    add (outKnobs, ParamIDs::output, "OUTPUT");
    add (outKnobs, ParamIDs::mix,    "MIX");

    addAndMakeVisible (dbxButton);
    dbxAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, ParamIDs::dbx, dbxButton);

    setSize (720, 470);
    startTimerHz (30);
}

CassetteEditor::~CassetteEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void CassetteEditor::timerCallback()
{
    // Reels turn at a steady pace, nudged by the wow so you can see the tape wobble
    reelAngle += 0.06f * (1.0f + 3.0f * processor.transportWobble.load());
    if (reelAngle > juce::MathConstants<float>::twoPi)
        reelAngle -= juce::MathConstants<float>::twoPi;
    repaint (cassetteArea.getSmallestIntegerContainer().expanded (2));
}

void CassetteEditor::drawCassette (juce::Graphics& g, juce::Rectangle<float> area)
{
    using namespace juce;

    // smoked window
    g.setColour (Colour (0xff0d0c0b));
    g.fillRoundedRectangle (area, 8.0f);
    g.setColour (Colour (0xff3a3835));
    g.drawRoundedRectangle (area, 8.0f, 1.5f);

    // cassette shell
    auto shell = area.reduced (14.0f, 12.0f);
    g.setColour (Colour (0xff2e2c29));
    g.fillRoundedRectangle (shell, 6.0f);

    // paper label
    auto label = shell.reduced (10.0f, 8.0f).withHeight (shell.getHeight() * 0.62f);
    g.setColour (Palette::cream);
    g.fillRoundedRectangle (label, 3.0f);
    g.setColour (Palette::accent);
    g.fillRect (label.withHeight (6.0f).withY (label.getY() + 6.0f));
    g.setColour (Colour (0xff3b2f25));
    g.setFont (FontOptions (11.0f, Font::italic));
    g.drawText ("side A  -  4 track master", label.withTrimmedTop (14.0f).withHeight (14.0f).reduced (8.0f, 0.0f),
                Justification::centredLeft);

    // window in the label showing reels
    auto window = label.reduced (label.getWidth() * 0.18f, 0.0f)
                       .withTrimmedTop (label.getHeight() * 0.45f).withTrimmedBottom (6.0f);
    g.setColour (Colour (0xff15130f));
    g.fillRoundedRectangle (window, window.getHeight() * 0.5f);

    const float reelR = window.getHeight() * 0.42f;
    const Point<float> leftC  { window.getX() + window.getHeight() * 0.55f, window.getCentreY() };
    const Point<float> rightC { window.getRight() - window.getHeight() * 0.55f, window.getCentreY() };

    // tape wound on the reels (left fuller than right)
    g.setColour (Colour (0xff4a3426));
    g.fillEllipse (Rectangle<float> (reelR * 2.0f, reelR * 2.0f).withCentre (leftC));
    g.fillEllipse (Rectangle<float> (reelR * 1.3f, reelR * 1.3f).withCentre (rightC));

    for (auto c : { leftC, rightC })
    {
        const float hubR = reelR * 0.45f;
        g.setColour (Palette::silverLight);
        g.fillEllipse (Rectangle<float> (hubR * 2.0f, hubR * 2.0f).withCentre (c));

        g.setColour (Colour (0xff15130f));
        for (int i = 0; i < 6; ++i)
        {
            const float a = reelAngle + (float) i * MathConstants<float>::twoPi / 6.0f;
            Path tooth;
            tooth.addRectangle (-1.2f, -hubR, 2.4f, hubR * 0.45f);
            g.fillPath (tooth, AffineTransform::rotation (a).translated (c));
        }
        g.fillEllipse (Rectangle<float> (hubR * 0.5f, hubR * 0.5f).withCentre (c));
    }

    // bottom of shell: head opening
    auto bottom = shell.withTop (label.getBottom() + 6.0f).reduced (shell.getWidth() * 0.22f, 2.0f);
    g.setColour (Colour (0xff1e1c1a));
    g.fillRoundedRectangle (bottom, 3.0f);
    g.setColour (Colour (0xff4a3426));
    g.fillRect (bottom.withHeight (3.0f).withY (bottom.getBottom() - 5.0f));
}

void CassetteEditor::paint (juce::Graphics& g)
{
    using namespace juce;

    auto r = getLocalBounds().toFloat();
    g.setGradientFill (ColourGradient (Palette::panelTop, 0.0f, 0.0f, Palette::panelBottom, 0.0f, r.getHeight(), false));
    g.fillAll();

    // silver top strip
    auto strip = r.withHeight (6.0f);
    g.setGradientFill (ColourGradient (Palette::silverLight, 0.0f, 0.0f, Palette::silverDark, r.getWidth(), 0.0f, false));
    g.fillRect (strip);

    // title
    g.setColour (Palette::cream);
    g.setFont (FontOptions (34.0f, Font::bold));
    g.drawText ("CASSETTE 4", Rectangle<float> (30.0f, 34.0f, 330.0f, 40.0f), Justification::centredLeft);
    g.setColour (Palette::accent);
    g.setFont (FontOptions (13.0f, Font::bold));
    g.drawText ("4-TRACK CASSETTE TAPE PROCESSOR", Rectangle<float> (32.0f, 76.0f, 330.0f, 18.0f), Justification::centredLeft);
    g.setColour (Palette::creamDim);
    g.setFont (FontOptions (12.0f));
    g.drawText ("dbx type II  /  3 3/4 ips", Rectangle<float> (32.0f, 96.0f, 330.0f, 16.0f), Justification::centredLeft);

    drawCassette (g, cassetteArea);

    // section headers and dividers
    auto section = [&g] (const String& name, Rectangle<float> area)
    {
        g.setColour (Palette::creamDim.withAlpha (0.35f));
        g.drawHorizontalLine ((int) area.getY() + 8, area.getX() + 70.0f, area.getRight());
        g.setColour (Palette::creamDim);
        g.setFont (FontOptions (11.0f, Font::bold));
        g.drawText (name, area.withHeight (16.0f), Justification::centredLeft);
    };

    section ("CHANNEL", { 30.0f, 168.0f, 660.0f, 16.0f });
    section ("TAPE",    { 30.0f, 320.0f, 400.0f, 16.0f });
    section ("OUT",     { 470.0f, 320.0f, 220.0f, 16.0f });
}

void CassetteEditor::resized()
{
    cassetteArea = { 380.0f, 22.0f, 310.0f, 130.0f };

    const int cell = 100;
    const int knobSize = 74;

    auto placeRow = [&] (std::vector<std::unique_ptr<Knob>>& knobs, int x, int y)
    {
        for (auto& k : knobs)
        {
            k->label.setBounds (x, y, cell, 18);
            k->slider.setBounds (x + (cell - knobSize) / 2 - 4, y + 18, knobSize + 8, knobSize + 22);
            x += cell;
        }
    };

    placeRow (channelKnobs, 30, 190);
    dbxButton.setBounds (30 + 5 * cell + 20, 196, 120, 110);

    placeRow (tapeKnobs, 30, 342);
    placeRow (outKnobs, 470, 342);
}
