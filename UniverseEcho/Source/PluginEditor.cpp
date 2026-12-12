#include "PluginEditor.h"

using namespace juce;

namespace Col
{
    const Colour black     { 0xff121212 };
    const Colour green     { 0xff3c6a36 };   // panel green
    const Colour greenDark { 0xff2c5228 };
    const Colour legend    { 0xfff2efe6 };   // white legends
    const Colour legendDim { 0xff9c988d };
    const Colour ink       { 0xff141414 };   // black legends on aluminium
    const Colour silver    { 0xffc9c9c4 };
    const Colour tolex     { 0xff0b0b0b };
    const Colour lid       { 0xff1d2120 };
    const Colour tape      { 0xff5a3a24 };
    const Colour amber     { 0xffffb13b };
    const Colour lamp      { 0xffff3a24 };
    const Colour accent    { 0xff4caf50 };
    const Colour vuGreen   { 0xff46d07a };
}

static Font font (float h, bool bold = false) { return Font (FontOptions (h, bold ? Font::bold : Font::plain)); }

//==============================================================================
EchoLookAndFeel::EchoLookAndFeel()
{
    setColour (ComboBox::backgroundColourId, Colour (0xff0d0d0d));
    setColour (ComboBox::outlineColourId, Colour (0xff3d3d3d));
    setColour (ComboBox::textColourId, Col::legend);
    setColour (ComboBox::arrowColourId, Col::amber);
    setColour (PopupMenu::backgroundColourId, Colour (0xff1a1a1a));
    setColour (PopupMenu::textColourId, Col::legend);
    setColour (PopupMenu::highlightedBackgroundColourId, Col::green);
    setColour (BubbleComponent::backgroundColourId, Colour (0xf0101010));
    setColour (BubbleComponent::outlineColourId, Col::green);
    setColour (TooltipWindow::textColourId, Col::legend);
}

Font EchoLookAndFeel::getComboBoxFont (ComboBox&) { return font (14.0f, true); }
Font EchoLookAndFeel::getPopupMenuFont() { return font (14.0f); }
Font EchoLookAndFeel::getSliderPopupFont (Slider&) { return font (14.0f, true); }

void EchoLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider& s)
{
    auto b = Rectangle<int> (x, y, w, h).toFloat();
    const auto c = b.getCentre();
    const float R = jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const float angle = a0 + pos * (a1 - a0);
    const bool isMode = s.getProperties().getWithDefault ("mode", false);
    auto circle = [&] (float r) { return Rectangle<float> (r * 2, r * 2).withCentre (c); };

    // White tick marks around the knob (none on the mode selector: it has its own dial)
    if (! isMode)
    {
        g.setColour (Col::legend.withAlpha (0.9f));
        for (int i = 0; i <= 10; ++i)
        {
            const float a = a0 + (a1 - a0) * (float) i / 10.0f;
            g.drawLine ({ c.getPointOnCircumference (R * 0.84f, a), c.getPointOnCircumference (R * 0.98f, a) }, i == 5 ? 2.0f : 1.4f);
        }
    }

    // Chrome knurled knob
    const float kr = R * (isMode ? 0.92f : 0.74f);
    g.setColour (Colours::black.withAlpha (0.55f));
    g.fillEllipse (circle (kr).translated (2.0f, 4.0f));
    ColourGradient rim (Colour (0xffe9e9e5), c.x - kr, c.y - kr, Colour (0xff5b5b57), c.x + kr, c.y + kr, false);
    rim.addColour (0.45, Colour (0xffbdbdb8));
    g.setGradientFill (rim);
    g.fillEllipse (circle (kr));
    g.setColour (Colours::black.withAlpha (0.35f));
    for (int i = 0; i < 60; ++i)
    {
        const float a = MathConstants<float>::twoPi * (float) i / 60.0f;
        g.drawLine ({ c.getPointOnCircumference (kr * 0.80f, a), c.getPointOnCircumference (kr * 0.995f, a) }, 0.9f);
    }
    // Brushed cap with concentric grain
    const float cr = kr * 0.74f;
    ColourGradient cap (Colour (0xfff7f7f4), c.x - cr * 0.5f, c.y - cr * 0.7f, Colour (0xff8f8f8a), c.x + cr * 0.6f, c.y + cr * 0.8f, true);
    g.setGradientFill (cap);
    g.fillEllipse (circle (cr));
    for (float rr = cr * 0.15f; rr < cr; rr += 1.6f)
    {
        g.setColour (Colours::white.withAlpha (std::fmod (rr, 3.2f) < 1.6f ? 0.07f : 0.0f));
        g.drawEllipse (circle (rr), 0.8f);
    }
    g.setColour (Colours::black.withAlpha (0.35f));
    g.drawEllipse (circle (cr), 1.0f);
    // Black index line
    g.setColour (Col::ink);
    g.drawLine ({ c.getPointOnCircumference (cr * 0.12f, angle), c.getPointOnCircumference (kr * 0.97f, angle) }, isMode ? 3.0f : 2.4f);
}

void EchoLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.5f);
    const bool on = b.getToggleState();
    Colour base = on ? Colour (0xff2c2c2c) : Colour (0xff1c1c1c);
    if (highlighted) base = base.brighter (0.1f);
    if (down) base = base.darker (0.2f);
    g.setColour (Colours::black.withAlpha (0.6f)); g.fillRoundedRectangle (r.translated (0, 1.5f), 3);
    ColourGradient grad (base.brighter (0.2f), 0, r.getY(), base.darker (0.3f), 0, r.getBottom(), false);
    g.setGradientFill (grad); g.fillRoundedRectangle (r, 3);
    g.setColour (on ? Col::amber.withAlpha (0.9f) : Colour (0xff444444));
    g.drawRoundedRectangle (r, 3, 1.0f);
}

void EchoLookAndFeel::drawButtonText (Graphics& g, TextButton& b, bool, bool)
{
    g.setColour (b.getToggleState() ? Col::amber : Col::legendDim);
    g.setFont (font (11.5f, true));
    g.drawText (b.getButtonText(), b.getLocalBounds(), Justification::centred);
}

//==============================================================================
void InputMeter::setLevel (float vu)
{
    const float next = shown + (vu - shown) * 0.3f;
    if (std::abs (next - shown) > 0.02f) { shown = next; repaint(); }
}

void InputMeter::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    // Chrome bezel, dark face, green scale - as on the original
    ColourGradient bezel (Colour (0xffd4d4d0), r.getX(), r.getY(), Colour (0xff5e5e5a), r.getRight(), r.getBottom(), false);
    g.setGradientFill (bezel); g.fillRoundedRectangle (r, 3);
    auto face = r.reduced (5);
    ColourGradient lit (Colour (0xff22261f), face.getCentreX(), face.getY(), Colour (0xff0f110e), face.getCentreX(), face.getBottom(), false);
    g.setGradientFill (lit); g.fillRect (face);

    auto vuToPos = [] (float db)
    {
        const float lo = std::pow (10.0f, -20.0f / 20.0f), hi = std::pow (10.0f, 3.0f / 20.0f);
        return jlimit (0.0f, 1.05f, (std::pow (10.0f, jlimit (-30.0f, 6.0f, db) / 20.0f) - lo) / (hi - lo));
    };
    const Point<float> pivot (face.getCentreX(), face.getBottom() + face.getHeight() * 0.7f);
    const float radius = face.getHeight() * 1.69f;
    auto angleFor = [&] (float db) { return -0.6f + 1.2f * vuToPos (db); };

    Path greenArc; greenArc.addCentredArc (pivot.x, pivot.y, radius * 0.86f, radius * 0.86f, 0, angleFor (-20), angleFor (0), true);
    g.setColour (Col::vuGreen); g.strokePath (greenArc, PathStrokeType (3.5f));
    Path red; red.addCentredArc (pivot.x, pivot.y, radius * 0.86f, radius * 0.86f, 0, angleFor (0), angleFor (3), true);
    g.setColour (Colour (0xffe0442e)); g.strokePath (red, PathStrokeType (3.5f));
    for (float db : { -20.0f, -10.0f, -7.0f, -5.0f, -3.0f, -2.0f, -1.0f, 0.0f, 1.0f, 2.0f, 3.0f })
    {
        const float a = angleFor (db);
        g.setColour (db > 0 ? Colour (0xffe0442e) : Col::vuGreen);
        g.drawLine ({ pivot.getPointOnCircumference (radius * 0.80f, a), pivot.getPointOnCircumference (radius * 0.86f, a) }, 1.2f);
    }
    g.setColour (Col::vuGreen);
    g.setFont (font (14.0f, true));
    g.drawText ("VU", face.withTrimmedTop (face.getHeight() * 0.50f).withHeight (16), Justification::centred);
    g.setColour (Colour (0xffe0442e));
    g.setFont (Font (FontOptions (11.0f, Font::italic)));
    g.drawText ("Jones", face.withTrimmedTop (face.getHeight() * 0.72f).withHeight (14), Justification::centred);

    g.saveState();
    g.reduceClipRegion (face.toNearestInt());
    const float a = angleFor (shown);
    g.setColour (Colour (0xfff0ede4));
    g.drawLine ({ pivot.getPointOnCircumference (radius * 0.45f, a), pivot.getPointOnCircumference (radius * 0.93f, a) }, 1.4f);
    g.restoreState();
    g.setColour (Colours::white.withAlpha (0.07f));
    g.fillRect (face.withHeight (face.getHeight() * 0.35f));
}

//==============================================================================
void LeverSwitch::paintButton (Graphics& g, bool highlighted, bool)
{
    auto r = getLocalBounds().toFloat();
    const bool up = getToggleState();
    g.setFont (font (10.0f, true));
    g.setColour (textColour.withAlpha (up ? 1.0f : 0.55f));
    g.drawText (upText, r.removeFromTop (13), Justification::centred);
    g.setColour (textColour.withAlpha (up ? 0.55f : 1.0f));
    g.drawText (downText, r.removeFromBottom (13), Justification::centred);

    const auto c = r.getCentre();
    g.setColour (Colour (0xff8d8d88)); g.fillEllipse (Rectangle<float> (22, 22).withCentre (c));
    g.setColour (Colour (0xff3b3b39)); g.drawEllipse (Rectangle<float> (22, 22).withCentre (c), 1.0f);
    g.setColour (Colour (0xffd6d6d2)); g.fillEllipse (Rectangle<float> (12, 12).withCentre (c));
    const float len = r.getHeight() * 0.46f;
    const Point<float> tipP (c.x, up ? c.y - len : c.y + len);
    g.setColour (Colours::black.withAlpha (0.4f));
    g.drawLine ({ c.translated (2, 2), tipP.translated (2, 2) }, 6.0f);
    ColourGradient chrome (Colour (0xfff2f2ef), c.x - 3, 0, Colour (0xff6e6e6a), c.x + 3, 0, false);
    g.setGradientFill (chrome);
    Path p; p.startNewSubPath (c); p.lineTo (tipP);
    g.strokePath (p, PathStrokeType (5.5f, PathStrokeType::curved, PathStrokeType::rounded));
    g.fillEllipse (Rectangle<float> (10, 10).withCentre (tipP));
    if (highlighted) { g.setColour (Colours::white.withAlpha (0.1f)); g.fillEllipse (Rectangle<float> (26, 26).withCentre (c)); }
}

void SlideSwitch::paintButton (Graphics& g, bool highlighted, bool)
{
    auto r = getLocalBounds().toFloat();
    const bool left = getToggleState();
    auto labels = r.removeFromBottom (12);
    g.setFont (font (9.5f, true));
    g.setColour (Col::ink.withAlpha (left ? 1.0f : 0.5f));
    g.drawText (leftText, labels.removeFromLeft (labels.getWidth() * 0.5f), Justification::centredLeft);
    g.setColour (Col::ink.withAlpha (left ? 0.5f : 1.0f));
    g.drawText (rightText, labels, Justification::centredRight);

    // Slot with grille marks, then the chrome slider
    auto slot = r.reduced (4, 6);
    g.setColour (Colour (0xff1a1a1a)); g.fillRoundedRectangle (slot, 2);
    g.setColour (Colour (0xff555555));
    for (float x = slot.getX() + 3; x < slot.getRight() - 2; x += 3)
        g.drawVerticalLine ((int) x, slot.getY() + 2, slot.getBottom() - 2);
    auto knob = Rectangle<float> (16, r.getHeight() - 4).withCentre ({ left ? slot.getX() + 10 : slot.getRight() - 10, r.getCentreY() });
    ColourGradient chrome (Colour (0xfff5f5f2), knob.getX(), knob.getY(), Colour (0xff7a7a76), knob.getRight(), knob.getBottom(), false);
    g.setGradientFill (chrome); g.fillRoundedRectangle (knob, 3);
    g.setColour (Colours::black.withAlpha (0.4f)); g.drawRoundedRectangle (knob, 3, 1.0f);
    if (highlighted) { g.setColour (Colours::white.withAlpha (0.15f)); g.fillRoundedRectangle (knob, 3); }
}

//==============================================================================
void TapeTransport::tick()
{
    const double p = proc.tapePosition.load();
    const int mode = roundToInt (proc.apvts.getRawParameterValue (PID::mode)->load());
    if (std::abs (p - lastPos) > 1.0e-4 || mode != lastMode)
    {
        capstanAngle += (float) ((p - lastPos) * 2.2);
        lastPos = p; lastMode = mode;
        repaint();
    }
}

void TapeTransport::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    ColourGradient bg (Col::lid.brighter (0.08f), 0, 0, Col::lid.darker (0.4f), 0, r.getHeight(), false);
    g.setGradientFill (bg); g.fillRoundedRectangle (r, 6);

    static constexpr bool heads[12][3] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 }, { 0, 1, 1 }, { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 },
                                           { 1, 1, 0 }, { 0, 1, 1 }, { 1, 0, 1 }, { 1, 1, 1 }, { 0, 0, 0 } };
    const int mode = jlimit (0, 11, roundToInt (proc.apvts.getRawParameterValue (PID::mode)->load()));
    const bool reverbOn = mode >= 4;

    // Geometry: heads spaced like the real head block (1 : 1.9 : 2.75 from the record head)
    const float tapeY = r.getHeight() * 0.64f;
    const float recX = 520.0f, unitPx = 105.0f;
    const float eraseX = recX - 75.0f;
    const float pbX[3] = { recX + unitPx * 1.0f, recX + unitPx * 1.9f, recX + unitPx * 2.75f };
    const float capX = pbX[2] + 95.0f;
    const double pos = lastPos;

    // Tape loop box
    auto box = Rectangle<float> (30, 26, 330, r.getHeight() - 52);
    g.setColour (Colour (0xff0e100f)); g.fillRoundedRectangle (box, 8);
    g.setColour (Colour (0xff3a3d3b)); g.drawRoundedRectangle (box, 8, 1.5f);
    g.saveState();
    g.reduceClipRegion (box.reduced (6).toNearestInt());
    for (int i = 0; i < 9; ++i)   // loose tape folded in the box
    {
        Path loop;
        const float yy = box.getY() + 26.0f + (float) i * 21.0f;
        const float shift = (float) std::fmod (pos * 6.0 + i * 13.0, 40.0);
        loop.startNewSubPath (box.getX() - 20 + shift, yy);
        for (float xx = box.getX() - 20; xx < box.getRight() + 40; xx += 40)
            loop.quadraticTo (xx + shift + 20, yy + (i % 2 ? 9.0f : -9.0f), xx + shift + 40, yy);
        g.setColour (Col::tape.withAlpha (0.65f));
        g.strokePath (loop, PathStrokeType (3.0f));
    }
    g.restoreState();
    g.setColour (Col::legendDim);
    g.setFont (font (10.0f, true));
    g.drawText ("TAPE LOOP", box.withTrimmedTop (box.getHeight() - 18), Justification::centred);

    // Tape path: out of the box, across the heads, round the capstan, back over the top
    Path path;
    path.startNewSubPath (box.getRight() - 4, tapeY);
    path.lineTo (capX, tapeY);
    path.quadraticTo (capX + 40, tapeY, capX + 40, tapeY - 40);
    path.lineTo (capX + 40, 70);
    path.quadraticTo (capX + 40, 44, capX, 44);
    path.lineTo (box.getRight() - 4, 44);
    g.setColour (Col::tape.darker (0.3f));
    g.strokePath (path, PathStrokeType (9.0f, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour (Col::tape);
    g.strokePath (path, PathStrokeType (7.0f, PathStrokeType::curved, PathStrokeType::rounded));
    // moving texture on the tape
    const float offset = (float) std::fmod (pos * unitPx, 18.0);
    g.setColour (Colours::black.withAlpha (0.25f));
    for (float xx = box.getRight() + offset; xx < capX; xx += 18.0f)
        g.drawVerticalLine ((int) xx, tapeY - 3, tapeY + 3);
    for (float xx = capX - offset; xx > box.getRight(); xx -= 18.0f)
        g.drawVerticalLine ((int) xx, 41, 47);

    auto drawHead = [&] (float x, const String& name, bool active, Colour glow)
    {
        auto h = Rectangle<float> (34, 36).withCentre ({ x, tapeY + 20 });
        if (active) { g.setColour (glow.withAlpha (0.25f)); g.fillRoundedRectangle (h.expanded (8), 8); }
        ColourGradient metal (Colour (0xffe1e1dd), h.getX(), h.getY(), Colour (0xff6c6c68), h.getRight(), h.getBottom(), false);
        g.setGradientFill (metal); g.fillRoundedRectangle (h, 5);
        g.setColour (Colour (0xff2a2a28)); g.fillRect (Rectangle<float> (2, 10).withCentre ({ x, h.getY() + 6 }));
        g.setColour (active ? glow : Col::legendDim);
        g.setFont (font (10.5f, true));
        g.drawText (name, Rectangle<float> (70, 14).withCentre ({ x, h.getBottom() + 14 }), Justification::centred);
    };
    drawHead (eraseX, "ERASE", false, Col::amber);
    drawHead (recX, "REC", true, Col::lamp);
    for (int k = 0; k < 3; ++k)
        drawHead (pbX[k], "PLAYBACK " + String (k + 1), heads[mode][k], Col::amber);

    // Capstan and pinch roller
    const Point<float> cap (capX, tapeY - 4);
    g.setColour (Colour (0xff111111)); g.fillEllipse (Rectangle<float> (40, 40).withCentre (cap.translated (0, 22)));
    ColourGradient capG (Colour (0xfff0f0ec), cap.x - 8, cap.y - 8, Colour (0xff70706b), cap.x + 8, cap.y + 8, true);
    g.setGradientFill (capG); g.fillEllipse (Rectangle<float> (16, 16).withCentre (cap));
    g.setColour (Colour (0xff2a2a2a));
    g.drawLine ({ cap, cap.getPointOnCircumference (7, capstanAngle) }, 1.5f);
    const Point<float> roll (capX, tapeY + 22);
    g.setColour (Colour (0xff1e1e1e)); g.fillEllipse (Rectangle<float> (34, 34).withCentre (roll));
    g.setColour (Colour (0xff444444));
    for (int i = 0; i < 3; ++i)
        g.drawLine ({ roll.getPointOnCircumference (5, capstanAngle * 0.47f + (float) i * 2.09f),
                      roll.getPointOnCircumference (15, capstanAngle * 0.47f + (float) i * 2.09f) }, 1.5f);
    g.setColour (Col::legendDim);
    g.setFont (font (10.5f, true));
    g.drawText ("CAPSTAN", Rectangle<float> (80, 14).withCentre ({ capX, tapeY + 52 }), Justification::centred);

    // Spring tank badge
    auto tank = Rectangle<float> (r.getRight() - 150, 26, 120, r.getHeight() - 52);
    g.setColour (Colour (0xff0e100f)); g.fillRoundedRectangle (tank, 6);
    g.setColour (reverbOn ? Col::accent : Colour (0xff3a3d3b)); g.drawRoundedRectangle (tank, 6, 1.5f);
    for (int s = 0; s < 3; ++s)
    {
        Path coil;
        const float x = tank.getX() + 30 + (float) s * 30;
        coil.startNewSubPath (x, tank.getY() + 22);
        for (float yy = tank.getY() + 22; yy < tank.getBottom() - 30; yy += 6)
            coil.quadraticTo (x + 6, yy + 3, x, yy + 6);
        g.setColour (reverbOn ? Col::silver : Col::silver.withAlpha (0.3f));
        g.strokePath (coil, PathStrokeType (1.2f));
    }
    g.setColour (reverbOn ? Col::accent : Col::legendDim);
    g.drawText ("SPRING REVERB", tank.withTrimmedTop (tank.getHeight() - 20), Justification::centred);

    // Head 1 time readout
    g.setColour (Col::legendDim);
    g.setFont (font (11.0f));
    const float h1 = proc.head1Ms.load();
    g.drawText ("HEAD 1  " + String (roundToInt (h1)) + " ms     HEAD 2  " + String (roundToInt (h1 * 1.9f))
                + " ms     HEAD 3  " + String (roundToInt (h1 * 2.75f)) + " ms",
                Rectangle<float> (recX - 60, r.getHeight() - 26, 420, 16), Justification::centredLeft);

    // Smoked perspex lid reflection
    ColourGradient glass (Colours::white.withAlpha (0.06f), 0, 0, Colours::transparentWhite, r.getWidth() * 0.5f, r.getHeight(), false);
    g.setGradientFill (glass); g.fillRoundedRectangle (r, 6);
}

//==============================================================================
// Front layout (design coordinates, lid closed), following the original panel:
//   silver name strip | black panel with green Mode Selector and green echo/tone panels | silver jack strip
namespace L
{
    constexpr float left = 34, right = 1166;
    constexpr float nameTop = 26, nameBottom = 96;
    constexpr float panelTop = 108, panelBottom = 410;
    constexpr float jackTop = 410, jackBottom = 492;
    constexpr float drawerTop = 516;
    constexpr int col[3] = { 94, 214, 334 };
    constexpr int colKnobY = 336, colKnobD = 86;
    constexpr int modeX = 503, modeY = 268, modeD = 112;
    constexpr int rk[3] = { 712, 836, 964 };
    constexpr int topRowY = 204, botRowY = 334, rowD = 80;
}

UniverseEchoEditor::Knob& UniverseEchoEditor::addKnob (const char* id, const String& name, int cx, int cy, int d)
{
    auto k = std::make_unique<Knob>();
    auto& s = k->slider;
    s.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (Slider::NoTextBox, true, 0, 0);
    s.setPopupDisplayEnabled (true, true, this);
    s.setBounds (cx - d / 2, cy - d / 2, d, d);
    front.addAndMakeVisible (s);
    k->attachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, id, s);

    k->label.setText (name, dontSendNotification);
    k->label.setFont (font (11.5f, true));
    k->label.setColour (Label::textColourId, Col::legend);
    k->label.setJustificationType (Justification::centredBottom);
    k->label.setBounds (cx - 70, cy - d / 2 - 34, 140, 30);
    k->label.setInterceptsMouseClicks (false, false);
    front.addAndMakeVisible (k->label);

    knobs.push_back (std::move (k));
    return *knobs.back();
}

UniverseEchoEditor::UniverseEchoEditor (UniverseEchoProcessor& p)
    : AudioProcessorEditor (&p), processor (p), transport (p)
{
    setLookAndFeel (&lnf);
    unit.painter = [] (Graphics& g) { g.fillAll (Col::tolex); };
    addAndMakeVisible (unit);
    front.setSize (designW, frontH);
    front.painter = [this] (Graphics& g) { paintFront (g); };
    unit.addAndMakeVisible (front);
    transport.setBounds (22, 16, designW - 44, lidH - 24);
    unit.addChildComponent (transport);

    // Left: meter, then the three volume columns
    meter.setBounds (130, 122, 168, 92);
    front.addAndMakeVisible (meter);
    addKnob (PID::output,  "OUTPUT\nVOLUME",     L::col[0], L::colKnobY, L::colKnobD);
    addKnob (PID::tapeAge, "TAPE\nAGE",          L::col[1], L::colKnobY, L::colKnobD);
    addKnob (PID::input,   "INSTRUMENT\nVOLUME", L::col[2], L::colKnobY, L::colKnobD);

    // Mode selector: 1 at about 7 o'clock round to 11, "Reverb only" (12) at the bottom
    modeKnob = &addKnob (PID::mode, "", L::modeX, L::modeY, L::modeD);
    modeKnob->slider.getProperties().set ("mode", true);
    modeKnob->slider.setRotaryParameters (MathConstants<float>::pi * 7.0f / 6.0f, MathConstants<float>::pi * 3.0f, true);
    modeKnob->slider.setPopupDisplayEnabled (false, false, nullptr);
    modeKnob->label.setVisible (false);

    // Right: tone row in the black inset, echo row on the green
    addKnob (PID::bass,      "BASS",          L::rk[0], L::topRowY, L::rowD);
    addKnob (PID::treble,    "TREBLE",        L::rk[1], L::topRowY, L::rowD);
    addKnob (PID::revVol,    "REVERB VOLUME", L::rk[2], L::topRowY, L::rowD);
    addKnob (PID::rate,      "REPEAT RATE",   L::rk[0], L::botRowY, L::rowD);
    addKnob (PID::intensity, "INTENSITY",     L::rk[1], L::botRowY, L::rowD);
    addKnob (PID::echoVol,   "ECHO VOLUME",   L::rk[2], L::botRowY, L::rowD);

    powerSwitch.setBounds (1112, 296, 40, 72);
    front.addAndMakeVisible (powerSwitch);
    powerAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, PID::power, powerSwitch);

    // Echo/Normal: the slide switch in the instrument jack box
    echoSwitch.setBounds (392, 440, 118, 42);
    front.addAndMakeVisible (echoSwitch);
    echoAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, PID::echoIn, echoSwitch);

    // Extras drawer
    const int ey = 536;
    presetBox.setBounds (110, ey, 260, 30);
    const auto& presets = getFactoryPresets();
    for (int i = 0; i < (int) presets.size(); ++i) presetBox.addItem (presets[(size_t) i].name, i + 1);
    presetBox.setSelectedId (processor.getCurrentProgram() + 1, dontSendNotification);
    presetBox.onChange = [this] { processor.setCurrentProgram (presetBox.getSelectedId() - 1); };
    front.addAndMakeVisible (presetBox);

    for (auto* sw : { &spliceSwitch, &drySwitch }) { sw->textColour = Col::legendDim.brighter (0.3f); front.addAndMakeVisible (*sw); }
    spliceSwitch.setBounds (440, 520, 50, 76);
    drySwitch.setBounds (510, 520, 50, 76);
    spliceAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, PID::splice, spliceSwitch);
    dryAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, PID::dry, drySwitch);

    lidButton.setBounds (1036, ey, 130, 30);
    lidButton.onClick = [this] { setLidOpen (! lidOpen); };
    front.addAndMakeVisible (lidButton);

    setResizable (true, true);
    setLidOpen (true);   // tape transport showing by default
    startTimerHz (30);
}

UniverseEchoEditor::~UniverseEchoEditor() { setLookAndFeel (nullptr); }

void UniverseEchoEditor::setLidOpen (bool open)
{
    const float scale = getWidth() > 0 ? (float) getWidth() / (float) designW : 0.85f;
    lidOpen = open;
    lidButton.setButtonText (open ? "CLOSE LID" : "OPEN LID");
    lidButton.setToggleState (open, dontSendNotification);
    transport.setVisible (open);
    unit.setSize (designW, designH());
    front.setTopLeftPosition (0, open ? lidH : 0);
    setResizeLimits (designW / 2, designH() / 2, designW * 3 / 2, designH() * 3 / 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) designW / (double) designH());
    setSize (roundToInt (designW * scale), roundToInt ((float) designH() * scale));
}

void UniverseEchoEditor::paint (Graphics& g) { g.fillAll (Col::tolex); }

void UniverseEchoEditor::resized() { unit.setTransform (AffineTransform::scale ((float) getWidth() / (float) designW)); }

void UniverseEchoEditor::paintFront (Graphics& g)
{
    using namespace L;
    const float W = (float) designW;
    Random rnd (5);

    // ---- Black tolex case, pebble grain
    g.fillAll (Col::tolex);
    for (int i = 0; i < 5000; ++i)
    {
        g.setColour (Colours::white.withAlpha (0.035f * rnd.nextFloat()));
        g.fillEllipse ((float) rnd.nextInt (designW), (float) rnd.nextInt ((int) jackBottom + 18), 2.5f, 2.0f);
    }
    // Recessed edge round the panel
    g.setColour (Colours::black);
    g.fillRoundedRectangle (left - 8, nameTop - 8, right - left + 16, jackBottom - nameTop + 16, 6);

    auto aluminium = [&] (Rectangle<float> r)
    {
        ColourGradient al (Colour (0xffdededa), 0, r.getY(), Colour (0xffa8a8a3), 0, r.getBottom(), false);
        g.setGradientFill (al); g.fillRect (r);
        for (int yy = (int) r.getY(); yy < (int) r.getBottom(); yy += 2)
        {
            g.setColour (Colours::white.withAlpha (0.04f + 0.06f * rnd.nextFloat()));
            g.drawHorizontalLine (yy, r.getX(), r.getRight());
        }
    };

    // ---- Name strip
    auto name = Rectangle<float> (left, nameTop, right - left, nameBottom - nameTop);
    aluminium (name);
    g.setColour (Col::ink);
    g.setFont (Font (FontOptions (40.0f, Font::bold)).withHorizontalScale (1.12f));
    g.drawText ("UNIVERSE ECHO", 70, (int) nameTop + 10, 400, 52, Justification::centredLeft);
    g.setFont (Font (FontOptions (30.0f, Font::bold)).withHorizontalScale (1.1f));
    g.drawText ("UE-201", 410, (int) nameTop + 16, 160, 44, Justification::centredLeft);
    // Jones logo, top right: a three-stripe "J" mark + JONES wordmark.
    // The mark is sized from the wordmark's actual ink bounds so their tops and bottoms line up.
    {
        const Font wordFont = Font (FontOptions (50.0f, Font::bold)).withHorizontalScale (1.02f);
        GlyphArrangement word;
        word.addLineOfText (wordFont, "JONES", 0.0f, 0.0f);
        Path outline;
        word.createPath (outline);
        const auto ink = outline.getBounds();                        // exact letter outlines, baseline at y = 0
        const float capTop = nameTop + (nameBottom - nameTop - ink.getHeight()) * 0.5f;
        const float baseline = capTop - ink.getY();
        const float textX = (right - 40) - ink.getWidth();
        word.moveRangeOfGlyphs (0, -1, textX - ink.getX(), baseline);

        const float top = capTop, bottom = capTop + ink.getHeight();
        const float h = bottom - top;
        const float sw = h * 0.30f;                                  // total width of the three stripes
        const float markW = h * 0.95f;
        const float x0 = textX - 11.0f - markW;
        const float l = x0 + sw * 0.5f, r = x0 + markW - sw * 0.5f;
        const float b = bottom - sw * 0.5f;                          // outer edge sits on the baseline
        const float rad = sw * 0.85f;
        Path j;
        j.startNewSubPath (r, top);                                  // butt end flush with the cap height
        j.lineTo (r, b - rad);
        j.quadraticTo (r, b, r - rad, b);
        j.lineTo (l + rad, b);
        j.quadraticTo (l, b, l, b - rad);
        j.lineTo (l, top + h * 0.55f);
        const Colour bg (0xffd0d0cb);
        g.setColour (Col::ink);  g.strokePath (j, PathStrokeType (sw, PathStrokeType::curved, PathStrokeType::butt));
        g.setColour (bg);        g.strokePath (j, PathStrokeType (sw * 0.62f, PathStrokeType::curved, PathStrokeType::butt));
        g.setColour (Col::ink);  g.strokePath (j, PathStrokeType (sw * 0.22f, PathStrokeType::curved, PathStrokeType::butt));

        g.setColour (Col::ink);
        word.draw (g);
    }
    // Black gap and thin aluminium rule under the name strip
    g.setColour (Colour (0xff0a0a0a)); g.fillRect (left, nameBottom, right - left, 6.0f);
    aluminium ({ left, nameBottom + 6, right - left, 4.0f });

    // ---- Black control panel
    auto panel = Rectangle<float> (left, panelTop, right - left, panelBottom - panelTop);
    g.setColour (Col::black); g.fillRect (panel);
    for (int i = 0; i < 1500; ++i)
    {
        g.setColour (Colours::white.withAlpha (0.02f * rnd.nextFloat()));
        g.fillRect (panel.getX() + rnd.nextFloat() * panel.getWidth(), panel.getY() + rnd.nextFloat() * panel.getHeight(), 1.5f, 1.5f);
    }

    // Peak lamp
    {
        const Point<float> c (84, 150);
        g.setColour (Colour (0xffbdbdb8)); g.fillEllipse (Rectangle<float> (24, 24).withCentre (c));
        g.setColour (Colour (0xff2a2a28)); g.fillEllipse (Rectangle<float> (18, 18).withCentre (c));
        if (peakLamp > 0) { g.setColour (Col::lamp.withAlpha (0.45f * peakLamp)); g.fillEllipse (Rectangle<float> (36, 36).withCentre (c)); }
        ColourGradient jewel (Col::lamp.brighter (0.6f), c.x - 3, c.y - 4, Col::lamp.darker (0.4f), c.x + 4, c.y + 5, true);
        if (peakLamp > 0.01f) g.setGradientFill (jewel); else g.setColour (Col::lamp.darker (2.2f));
        g.fillEllipse (Rectangle<float> (14, 14).withCentre (c));
        g.setColour (Col::legend);
        g.setFont (font (10.5f, true));
        g.drawFittedText ("PEAK\nLEVEL", Rectangle<int> (44, 168, 80, 28), Justification::centredTop, 2);
    }

    // Thin green column dividers on the left (they run down into the jack boxes)
    g.setColour (Col::green.brighter (0.2f));
    for (float x : { 154.0f, 274.0f })
        g.fillRect (x, 248.0f, 1.6f, panelBottom - 248.0f);
    for (int c : col)   // little green tails from each knob to its jack box
        g.fillRect ((float) c - 0.8f, (float) colKnobY + colKnobD * 0.5f + 4, 1.6f, panelBottom - (colKnobY + colKnobD * 0.5f + 4));

    // ---- Mode selector panel (green)
    auto modePanel = Rectangle<float> (396, 120, 214, 278);
    g.setColour (Col::green); g.fillRoundedRectangle (modePanel, 8);
    g.setColour (Colours::black.withAlpha (0.25f)); g.drawRoundedRectangle (modePanel, 8, 1.0f);
    g.setColour (Col::legend);
    g.setFont (font (14.0f, true));
    g.drawText ("MODE SELECTOR", modePanel.withHeight (34).translated (0, 4), Justification::centred);
    {
        const Point<float> mc ((float) modeX, (float) modeY);
        const auto rp = modeKnob->slider.getRotaryParameters();
        auto angleOf = [&] (float i) { return rp.startAngleRadians + (rp.endAngleRadians - rp.startAngleRadians) * i / 11.0f; };
        const float rIn = 68, rOut = 90;
        // White band around positions 1-11, with the numbers inside it
        Path band;
        band.addCentredArc (mc.x, mc.y, rOut, rOut, 0, angleOf (-0.45f), angleOf (10.45f), true);
        g.setColour (Col::legend); g.strokePath (band, PathStrokeType (2.0f));
        Path bandIn;
        bandIn.addCentredArc (mc.x, mc.y, rIn, rIn, 0, angleOf (-0.45f), angleOf (10.45f), true);
        g.strokePath (bandIn, PathStrokeType (1.6f));
        g.setFont (font (14.0f, true));
        for (int i = 0; i < 11; ++i)
        {
            const float a = angleOf ((float) i);
            g.drawLine ({ mc.getPointOnCircumference (rIn, a - 0.27f), mc.getPointOnCircumference (rOut, a - 0.27f) }, 1.0f);
            g.drawText (String (i + 1), Rectangle<float> (22, 16).withCentre (mc.getPointOnCircumference ((rIn + rOut) * 0.5f, a)), Justification::centred);
        }
        g.drawLine ({ mc.getPointOnCircumference (rIn, angleOf (10.45f)), mc.getPointOnCircumference (rOut, angleOf (10.45f)) }, 1.0f);
        // Group names along the outside of the band
        g.setFont (font (9.5f, true));
        auto along = [&] (const String& text, float fromI, float toI, float r)
        {
            const int n = text.length();
            for (int k = 0; k < n; ++k)
            {
                const float a = angleOf (fromI + (toI - fromI) * (float) k / (float) jmax (1, n - 1));
                const auto p = mc.getPointOnCircumference (r, a);
                g.saveState();
                g.addTransform (AffineTransform::rotation (a, p.x, p.y));
                g.drawText (String::charToString (text[k]), Rectangle<float> (12, 12).withCentre (p), Justification::centred);
                g.restoreState();
            }
        };
        along ("REPEAT", 0.2f, 2.8f, rOut + 9);
        along ("REVERB ECHO", 4.6f, 9.6f, rOut + 9);
        g.setFont (font (11.5f, true));
        g.drawFittedText ("REVERB\nONLY", Rectangle<int> ((int) mc.x - 50, (int) mc.y + 92, 100, 30), Justification::centred, 2);
    }

    // ---- Echo / tone panel (green) with the black inset for the tone row
    auto rightPanel = Rectangle<float> (624, 120, right - 12 - 624, 278);
    g.setColour (Col::green); g.fillRoundedRectangle (rightPanel, 8);
    g.setColour (Colours::black.withAlpha (0.25f)); g.drawRoundedRectangle (rightPanel, 8, 1.0f);
    auto inset = Rectangle<float> (640, 134, 1080 - 640, 132);
    g.setColour (Col::black); g.fillRoundedRectangle (inset, 6);
    g.setColour (Col::legend);
    g.setFont (font (11.5f, true));
    g.drawText ("POWER", 1080, 268, 90, 16, Justification::centred);
    g.setFont (font (10.0f, true));
    g.drawText ("STRAIGHT", rk[2] - 78, botRowY + 34, 60, 14, Justification::centredRight);
    g.drawText ("ECHO", rk[2] + 22, botRowY + 34, 50, 14, Justification::centredLeft);
    {
        const Point<float> c (1082, 334);   // power pilot lamp
        g.setColour (Colour (0xffbdbdb8)); g.fillEllipse (Rectangle<float> (22, 22).withCentre (c));
        if (powered) { g.setColour (Col::lamp.withAlpha (0.4f)); g.fillEllipse (Rectangle<float> (30, 30).withCentre (c)); }
        g.setColour (powered ? Col::lamp : Col::lamp.darker (2.4f));
        g.fillEllipse (Rectangle<float> (14, 14).withCentre (c));
    }

    // ---- Jack strip
    auto jacks = Rectangle<float> (left, jackTop, right - left, jackBottom - jackTop);
    aluminium (jacks);
    auto box = [&] (Rectangle<float> r, const String& label)
    {
        g.setColour (Colours::black.withAlpha (0.55f));
        g.drawRoundedRectangle (r, 3, 1.4f);
        g.setColour (Col::ink);
        g.setFont (font (11.0f, true));
        g.drawText (label, r.withHeight (16).translated (8, 3), label.length() > 6 ? Justification::centredLeft : Justification::centred);
    };
    auto jack = [&] (Point<float> c, Colour ring)
    {
        g.setColour (Colour (0xff6d6d69)); g.fillEllipse (Rectangle<float> (30, 30).withCentre (c));
        g.setColour (ring); g.drawEllipse (Rectangle<float> (26, 26).withCentre (c), 3.0f);
        ColourGradient nut (Colour (0xffeeeeea), c.x - 8, c.y - 8, Colour (0xff6a6a66), c.x + 8, c.y + 8, false);
        g.setGradientFill (nut); g.fillEllipse (Rectangle<float> (20, 20).withCentre (c));
        g.setColour (Colours::black); g.fillEllipse (Rectangle<float> (10, 10).withCentre (c));
    };
    const float jy = jackTop + 48;
    box ({ 40, jackTop + 8, 110, 72 }, "MIC");                jack ({ 95, jy }, Colour (0xff8d8d88));
    box ({ 160, jackTop + 8, 110, 72 }, "MIC");               jack ({ 215, jy }, Colour (0xff8d8d88));
    box ({ 280, jackTop + 8, 240, 72 }, "INSTRUMENT");        jack ({ 318, jy }, Colour (0xff4fb7a8));
    box ({ 540, jackTop + 8, 120, 72 }, "FROM P.A.");         jack ({ 600, jy }, Colour (0xff3f9a4e));
    box ({ 820, jackTop + 8, 180, 72 }, "OUT PUT");           jack ({ 960, jy }, Colour (0xffc8553d));
    box ({ 1010, jackTop + 8, 150, 72 }, "FOOT SW");          jack ({ 1040, jy }, Colour (0xff8d8d88));
    g.setColour (Col::ink);
    g.setFont (font (11.0f, true));
    g.drawText ("ECHO CANCEL", 1062, (int) jy - 8, 96, 16, Justification::centredLeft);

    // ---- Extras drawer (not on the original)
    auto drawer = Rectangle<float> (16, drawerTop, W - 32, (float) frontH - drawerTop - 6);
    g.setColour (Colour (0xff1c1c1c)); g.fillRoundedRectangle (drawer, 5);
    g.setColour (Colour (0xff353535)); g.drawRoundedRectangle (drawer, 5, 1.0f);
    g.setColour (Col::legendDim);
    g.setFont (font (10.5f, true));
    g.drawText ("PRESET", 36, 536, 70, 30, Justification::centredLeft);
    g.setColour (Col::legendDim.withAlpha (0.55f));
    g.setFont (font (10.0f));
    g.drawText ("UNIVERSE EXTRAS  -  not on the original", 620, 536, 380, 30, Justification::centredLeft);
}

void UniverseEchoEditor::timerCallback()
{
    const float pk = processor.inputPeak.load();
    meter.setLevel (Decibels::gainToDecibels (pk, -60.0f) + 12.0f);   // 0 VU = -12 dBFS
    const float lampTarget = pk > 0.84f ? 1.0f : 0.0f;                // lights around -1.5 dBFS
    const float newLamp = jmax (lampTarget, peakLamp * 0.8f);
    if (std::abs (newLamp - peakLamp) > 0.01f) { peakLamp = newLamp; front.repaint (60, 126, 50, 50); }
    const bool on = processor.apvts.getRawParameterValue (PID::power)->load() > 0.5f;
    if (on != powered) { powered = on; front.repaint (1060, 312, 44, 44); }
    if (lidOpen) transport.tick();
    if (presetBox.getSelectedId() != processor.getCurrentProgram() + 1)
        presetBox.setSelectedId (processor.getCurrentProgram() + 1, dontSendNotification);
}
