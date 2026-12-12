#include "PluginEditor.h"

using namespace juce;

namespace Col
{
    const Colour panel     { 0xff151515 };
    const Colour panelEdge { 0xff2b2b2b };
    const Colour legend    { 0xffeeeae0 };
    const Colour legendDim { 0xff9c988d };
    const Colour silver    { 0xffc9c9c4 };
    const Colour tolex     { 0xff0b0b0b };
    const Colour lid       { 0xff1d2120 };
    const Colour tape      { 0xff5a3a24 };
    const Colour amber     { 0xffffb13b };
    const Colour lamp      { 0xffff3a24 };
    const Colour accent    { 0xff3fa66a };   // green trim
}

static Font font (float h, bool bold = false) { return Font (FontOptions (h, bold ? Font::bold : Font::plain)); }

//==============================================================================
EchoLookAndFeel::EchoLookAndFeel()
{
    setColour (Slider::textBoxTextColourId, Col::legendDim);
    setColour (ComboBox::backgroundColourId, Colour (0xff0d0d0d));
    setColour (ComboBox::outlineColourId, Colour (0xff3d3d3d));
    setColour (ComboBox::textColourId, Col::legend);
    setColour (ComboBox::arrowColourId, Col::amber);
    setColour (PopupMenu::backgroundColourId, Colour (0xff1a1a1a));
    setColour (PopupMenu::textColourId, Col::legend);
    setColour (PopupMenu::highlightedBackgroundColourId, Col::accent.withAlpha (0.6f));
}

Font EchoLookAndFeel::getComboBoxFont (ComboBox&) { return font (14.0f, true); }
Font EchoLookAndFeel::getPopupMenuFont() { return font (14.0f); }

Label* EchoLookAndFeel::createSliderTextBox (Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (font (11.0f));
    l->setJustificationType (Justification::centred);
    return l;
}

void EchoLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider& s)
{
    const String style = s.getProperties().getWithDefault ("knob", "re");
    auto b = Rectangle<int> (x, y, w, h).toFloat();
    const auto c = b.getCentre();
    const float R = jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const float angle = a0 + pos * (a1 - a0);
    auto circle = [&] (float r) { return Rectangle<float> (r * 2, r * 2).withCentre (c); };

    if (style == "mode")
    {
        // Big chrome selector with a grip bar
        const float kr = R * 0.62f;
        g.setColour (Colours::black.withAlpha (0.55f)); g.fillEllipse (circle (kr).translated (2, 4));
        ColourGradient chrome (Colour (0xfff4f4f1), c.x - kr, c.y - kr, Colour (0xff5d5d5a), c.x + kr, c.y + kr, false);
        chrome.addColour (0.5, Colour (0xffa9a9a5));
        g.setGradientFill (chrome); g.fillEllipse (circle (kr));
        g.setColour (Colours::black.withAlpha (0.25f));
        for (int i = 0; i < 48; ++i)
        {
            const float a = MathConstants<float>::twoPi * (float) i / 48.0f;
            g.drawLine ({ c.getPointOnCircumference (kr * 0.9f, a), c.getPointOnCircumference (kr, a) }, 1.0f);
        }
        ColourGradient face (Colour (0xff2a2a2a), c.x, c.y - kr, Colour (0xff070707), c.x, c.y + kr, false);
        g.setGradientFill (face); g.fillEllipse (circle (kr * 0.82f));
        Path bar;
        bar.addRoundedRectangle (-kr * 0.16f, -kr * 0.80f, kr * 0.32f, kr * 1.60f, kr * 0.12f);
        ColourGradient barG (Colour (0xff3d3d3d), -kr * 0.16f, 0, Colour (0xff111111), kr * 0.16f, 0, false);
        g.setGradientFill (barG);
        g.fillPath (bar, AffineTransform::rotation (angle).translated (c));
        Path tip;
        tip.addTriangle (0, -kr * 0.98f, -kr * 0.09f, -kr * 0.80f, kr * 0.09f, -kr * 0.80f);
        tip.addRectangle (-1.5f, -kr * 0.80f, 3.0f, kr * 0.45f);
        g.setColour (Col::legend);
        g.fillPath (tip, AffineTransform::rotation (angle).translated (c));
        return;
    }

    // Front panel knob: black knurled skirt, aluminium cap, white line. Scale 0-10 around it.
    const bool scale = s.getProperties().getWithDefault ("scale", true);
    if (scale)
    {
        g.setFont (font (9.5f));
        for (int i = 0; i <= 10; ++i)
        {
            const float a = a0 + (a1 - a0) * (float) i / 10.0f;
            g.setColour (Col::legendDim);
            g.drawLine ({ c.getPointOnCircumference (R * 0.80f, a), c.getPointOnCircumference (R * 0.86f, a) }, 1.0f);
            if (i % 2 == 0)
            {
                g.setColour (Col::legend.withAlpha (0.8f));
                g.drawText (String (i), Rectangle<float> (16, 10).withCentre (c.getPointOnCircumference (R * 0.97f, a)), Justification::centred);
            }
        }
    }
    const float kr = R * (scale ? 0.66f : 0.80f);
    g.setColour (Colours::black.withAlpha (0.5f)); g.fillEllipse (circle (kr).translated (1.5f, 3));
    ColourGradient skirt (Colour (0xff383838), c.x, c.y - kr, Colour (0xff050505), c.x, c.y + kr, false);
    g.setGradientFill (skirt); g.fillEllipse (circle (kr));
    g.setColour (Colours::white.withAlpha (0.06f));
    for (int i = 0; i < 40; ++i)
    {
        const float a = MathConstants<float>::twoPi * (float) i / 40.0f;
        g.drawLine ({ c.getPointOnCircumference (kr * 0.84f, a), c.getPointOnCircumference (kr * 0.99f, a) }, 1.0f);
    }
    const float cr = kr * 0.62f;
    ColourGradient cap (Colour (0xffeeeeea), c.x - cr * 0.6f, c.y - cr * 0.7f, Colour (0xff85857f), c.x + cr * 0.6f, c.y + cr * 0.8f, true);
    g.setGradientFill (cap); g.fillEllipse (circle (cr));
    g.setColour (Colours::black.withAlpha (0.35f)); g.drawEllipse (circle (cr), 0.8f);
    g.setColour (Col::legend);
    g.drawLine ({ c.getPointOnCircumference (cr * 1.05f, angle), c.getPointOnCircumference (kr * 0.97f, angle) }, 2.4f);
    g.setColour (Colours::black.withAlpha (0.7f));
    g.drawLine ({ c.getPointOnCircumference (cr * 0.2f, angle), c.getPointOnCircumference (cr * 0.92f, angle) }, 1.6f);
}

void EchoLookAndFeel::drawToggleButton (Graphics& g, ToggleButton& b, bool, bool)
{
    g.setColour (Col::legend);
    g.drawText (b.getButtonText(), b.getLocalBounds(), Justification::centred);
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
    g.setColour (Colour (0xff050505)); g.fillRoundedRectangle (r, 5);
    g.setColour (Col::silver.withAlpha (0.7f)); g.drawRoundedRectangle (r.reduced (1), 5, 1.5f);
    auto face = r.reduced (6);
    // Backlit, slightly green face
    ColourGradient lit (Colour (0xffe9f0cf), face.getCentreX(), face.getY(), Colour (0xffb9c58f), face.getCentreX(), face.getBottom(), false);
    g.setGradientFill (lit); g.fillRoundedRectangle (face, 3);

    auto vuToPos = [] (float db)
    {
        const float lo = std::pow (10.0f, -20.0f / 20.0f), hi = std::pow (10.0f, 3.0f / 20.0f);
        return jlimit (0.0f, 1.05f, (std::pow (10.0f, jlimit (-30.0f, 6.0f, db) / 20.0f) - lo) / (hi - lo));
    };
    const Point<float> pivot (face.getCentreX(), face.getBottom() + face.getHeight() * 0.45f);
    const float radius = face.getHeight() * 1.15f;
    auto angleFor = [&] (float db) { return -0.78f + 1.56f * vuToPos (db); };

    Path red; red.addCentredArc (pivot.x, pivot.y, radius * 0.86f, radius * 0.86f, 0, angleFor (0), angleFor (3), true);
    g.setColour (Colour (0xffc32a1c)); g.strokePath (red, PathStrokeType (4.0f));
    Path blk; blk.addCentredArc (pivot.x, pivot.y, radius * 0.86f, radius * 0.86f, 0, angleFor (-20), angleFor (0), true);
    g.setColour (Colour (0xff1a1a14)); g.strokePath (blk, PathStrokeType (1.2f));
    g.setFont (font (9.0f));
    for (float db : { -20.0f, -10.0f, -7.0f, -5.0f, -3.0f, -1.0f, 0.0f, 1.0f, 2.0f, 3.0f })
    {
        const float a = angleFor (db);
        g.setColour (db > 0 ? Colour (0xffc32a1c) : Colour (0xff1a1a14));
        g.drawLine ({ pivot.getPointOnCircumference (radius * 0.86f, a), pivot.getPointOnCircumference (radius * 0.93f, a) }, 1.1f);
        if (db == -20 || db == -10 || db == -5 || db == 0 || db == 3)
            g.drawText (db > 0 ? "+" + String ((int) db) : String ((int) std::abs (db)),
                        Rectangle<float> (22, 11).withCentre (pivot.getPointOnCircumference (radius * 1.01f, a)), Justification::centred);
    }
    g.setColour (Colour (0xff1a1a14));
    g.setFont (font (12.0f, true));
    g.drawText ("VU", face.withTrimmedTop (face.getHeight() * 0.5f).withHeight (14), Justification::centred);

    g.saveState();
    g.reduceClipRegion (face.toNearestInt());
    const float a = angleFor (shown);
    g.setColour (Colour (0xff101010));
    g.drawLine ({ pivot.getPointOnCircumference (radius * 0.4f, a), pivot.getPointOnCircumference (radius * 0.98f, a) }, 1.5f);
    g.restoreState();
    g.setColour (Colours::white.withAlpha (0.08f));
    g.fillRoundedRectangle (face.withHeight (face.getHeight() * 0.4f), 3);
}

//==============================================================================
void LeverSwitch::paintButton (Graphics& g, bool highlighted, bool)
{
    auto r = getLocalBounds().toFloat();
    const bool up = getToggleState();
    g.setFont (font (10.0f, true));
    g.setColour (up ? Col::legend : Col::legendDim);
    g.drawText (upText, r.removeFromTop (13), Justification::centred);
    g.setColour (up ? Col::legendDim : Col::legend);
    g.drawText (downText, r.removeFromBottom (13), Justification::centred);

    const auto c = r.getCentre();
    // Hex nut + washer
    g.setColour (Colour (0xff8d8d88)); g.fillEllipse (Rectangle<float> (22, 22).withCentre (c));
    g.setColour (Colour (0xff3b3b39)); g.drawEllipse (Rectangle<float> (22, 22).withCentre (c), 1.0f);
    g.setColour (Colour (0xffd6d6d2)); g.fillEllipse (Rectangle<float> (12, 12).withCentre (c));
    // Bat handle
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
UniverseEchoEditor::Knob& UniverseEchoEditor::addKnob (const char* id, const String& name, const String& style,
                                                       int cx, int cy, int d, bool textBox)
{
    auto k = std::make_unique<Knob>();
    auto& s = k->slider;
    s.setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    s.setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    s.setColour (Slider::textBoxTextColourId, Col::legendDim);
    s.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (textBox ? Slider::TextBoxBelow : Slider::NoTextBox, true, d + 20, 14);
    s.getProperties().set ("knob", style);
    s.setBounds (cx - d / 2 - 10, cy - d / 2, d + 20, d + (textBox ? 16 : 0));
    if (! textBox) s.setPopupDisplayEnabled (true, true, this);
    unit.addAndMakeVisible (s);
    k->attachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, id, s);

    k->label.setText (name, dontSendNotification);
    k->label.setFont (font (11.0f, true));
    k->label.setColour (Label::textColourId, Col::legend);
    k->label.setJustificationType (Justification::centred);
    k->label.setBounds (cx - 60, cy - d / 2 - 18, 120, 15);
    k->label.setInterceptsMouseClicks (false, false);
    unit.addAndMakeVisible (k->label);

    knobs.push_back (std::move (k));
    return *knobs.back();
}

UniverseEchoEditor::UniverseEchoEditor (UniverseEchoProcessor& p)
    : AudioProcessorEditor (&p), processor (p), transport (p)
{
    setLookAndFeel (&lnf);
    unit.setSize (designW, designH);
    unit.painter = [this] (Graphics& g) { paintUnit (g); };
    addAndMakeVisible (unit);

    transport.setBounds (22, 20, designW - 44, 272);
    unit.addAndMakeVisible (transport);

    // ---- Front panel
    addKnob (PID::input, "INPUT VOLUME", "re", 92, 462, 78);
    meter.setBounds (222, 392, 160, 112);
    unit.addAndMakeVisible (meter);

    echoSwitch.setBounds (165, 440, 44, 78);
    unit.addAndMakeVisible (echoSwitch);
    echoAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, PID::echoIn, echoSwitch);

    modeKnob = &addKnob (PID::mode, "", "mode", 540, 462, 128, false);
    modeKnob->slider.setRotaryParameters (MathConstants<float>::pi * 1.18f, MathConstants<float>::pi * 2.82f, true);
    modeKnob->slider.setPopupDisplayEnabled (false, false, nullptr);
    modeKnob->label.setVisible (false);

    const int row = 462, d = 66;
    addKnob (PID::bass,      "BASS",          "re", 700, row, d);
    addKnob (PID::treble,    "TREBLE",        "re", 788, row, d);
    addKnob (PID::revVol,    "REVERB VOLUME", "re", 876, row, d);
    addKnob (PID::rate,      "REPEAT RATE",   "re", 976, row, d);
    addKnob (PID::intensity, "INTENSITY",     "re", 1064, row, d);
    addKnob (PID::echoVol,   "ECHO VOLUME",   "re", 1146, row, d);

    // ---- Extras strip
    presetBox.setBounds (150, 588, 250, 30);
    const auto& presets = getFactoryPresets();
    for (int i = 0; i < (int) presets.size(); ++i) presetBox.addItem (presets[(size_t) i].name, i + 1);
    presetBox.setSelectedId (processor.getCurrentProgram() + 1, dontSendNotification);
    presetBox.onChange = [this] { processor.setCurrentProgram (presetBox.getSelectedId() - 1); };
    unit.addAndMakeVisible (presetBox);

    auto* tapeParam = processor.apvts.getParameter (PID::tapeAge);
    tapeAtt = std::make_unique<ParameterAttachment> (*tapeParam, [this] (float v)
    {
        for (int i = 0; i < tapeButtons.size(); ++i) tapeButtons[i]->setToggleState (i == roundToInt (v), dontSendNotification);
    });
    const char* ages[] = { "NEW", "USED", "OLD" };
    for (int i = 0; i < 3; ++i)
    {
        auto* b = tapeButtons.add (new TextButton (ages[i]));
        b->setBounds (500 + i * 62, 588, 58, 30);
        b->onClick = [this, i] { tapeAtt->setValueAsCompleteGesture ((float) i); };
        unit.addAndMakeVisible (b);
    }
    tapeAtt->sendInitialUpdate();

    spliceSwitch.setBounds (722, 570, 50, 66);
    unit.addAndMakeVisible (spliceSwitch);
    spliceAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, PID::splice, spliceSwitch);
    drySwitch.setBounds (790, 570, 50, 66);
    unit.addAndMakeVisible (drySwitch);
    dryAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, PID::dry, drySwitch);

    auto& out = addKnob (PID::output, "OUTPUT", "re", 900, 606, 34, false);
    out.slider.getProperties().set ("scale", false);
    out.label.setBounds (840, 598, 40, 15);
    out.label.setFont (font (10.0f, true));

    setResizable (true, true);
    setResizeLimits (designW / 2, designH / 2, designW * 3 / 2, designH * 3 / 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) designW / (double) designH);
    setSize (designW * 85 / 100, designH * 85 / 100);
    startTimerHz (30);
}

UniverseEchoEditor::~UniverseEchoEditor() { setLookAndFeel (nullptr); }

void UniverseEchoEditor::paint (Graphics& g) { g.fillAll (Col::tolex); }

void UniverseEchoEditor::resized() { unit.setTransform (AffineTransform::scale ((float) getWidth() / (float) designW)); }

void UniverseEchoEditor::paintUnit (Graphics& g)
{
    // Tolex body
    g.fillAll (Col::tolex);
    Random rnd (3);
    for (int i = 0; i < 2200; ++i)
    {
        g.setColour (Colours::white.withAlpha (0.02f * rnd.nextFloat()));
        g.fillRect ((float) rnd.nextInt (designW), (float) rnd.nextInt (designH), 2.0f, 2.0f);
    }

    // Front panel
    auto panel = Rectangle<float> (14, 304, (float) designW - 28, 260);
    ColourGradient pg (Col::panel.brighter (0.08f), 0, panel.getY(), Col::panel.darker (0.3f), 0, panel.getBottom(), false);
    g.setGradientFill (pg); g.fillRoundedRectangle (panel, 5);
    g.setColour (Col::silver.withAlpha (0.55f)); g.drawRoundedRectangle (panel.reduced (1), 5, 1.4f);
    g.setColour (Col::accent); g.fillRect (panel.getX() + 20, panel.getY() + 56, panel.getWidth() - 40, 2.0f);

    // Name plate
    g.setColour (Col::legend);
    g.setFont (font (25.0f, true));
    g.drawText ("JONES", 36, 314, 120, 30, Justification::centredLeft);
    g.setFont (font (15.0f, true));
    g.drawText ("UNIVERSE ECHO", 128, 320, 200, 22, Justification::centredLeft);
    g.setColour (Col::accent);
    g.setFont (font (12.0f, true));
    g.drawText ("UE-201", 262, 322, 80, 20, Justification::centredLeft);
    g.setColour (Col::legendDim);
    g.setFont (font (10.5f));
    g.drawText ("TAPE ECHO  /  SPRING REVERB", 330, 322, 240, 20, Justification::centredLeft);

    // Section captions
    g.setFont (font (11.0f, true));
    g.setColour (Col::legendDim);
    g.drawText ("INPUT LEVEL", 222, 374, 160, 14, Justification::centred);
    g.drawText ("TONE", 650, 366, 180, 14, Justification::centred);
    g.drawText ("REVERB", 836, 366, 80, 14, Justification::centred);
    g.drawText ("ECHO", 930, 366, 250, 14, Justification::centred);
    g.setColour (Col::legendDim.withAlpha (0.5f));
    g.drawLine (660, 381, 820, 381, 1.0f);
    g.drawLine (940, 381, 1180, 381, 1.0f);

    // Peak lamp
    const Point<float> lampC (187, 404);
    g.setColour (Col::legendDim); g.setFont (font (10.0f, true));
    g.drawText ("PEAK", Rectangle<float> (50, 12).withCentre ({ lampC.x, lampC.y - 18 }), Justification::centred);
    g.setColour (Colour (0xff8d8d88)); g.fillEllipse (Rectangle<float> (18, 18).withCentre (lampC));
    if (peakLamp > 0) { g.setColour (Col::lamp.withAlpha (0.4f * peakLamp)); g.fillEllipse (Rectangle<float> (30, 30).withCentre (lampC)); }
    g.setColour (Col::lamp.interpolatedWith (Col::lamp.darker (2.5f), 1.0f - peakLamp));
    g.fillEllipse (Rectangle<float> (12, 12).withCentre (lampC));

    // Mode selector dial plate
    const Point<float> mc (540, 462);
    const auto rp = modeKnob->slider.getRotaryParameters();
    auto angleOf = [&] (int i) { return rp.startAngleRadians + (rp.endAngleRadians - rp.startAngleRadians) * (float) i / 11.0f; };
    g.setFont (font (14.0f, true));
    for (int i = 0; i < 12; ++i)
    {
        g.setColour (Col::legend);
        g.drawText (String (i + 1), Rectangle<float> (26, 16).withCentre (mc.getPointOnCircumference (84, angleOf (i))), Justification::centred);
        g.setColour (Col::legendDim);
        g.drawLine ({ mc.getPointOnCircumference (68, angleOf (i)), mc.getPointOnCircumference (74, angleOf (i)) }, 1.2f);
    }
    auto arc = [&] (int from, int to, Colour c, const String& text, float textAngle)
    {
        Path a;
        a.addCentredArc (mc.x, mc.y, 100, 100, 0, angleOf (from) - 0.1f, angleOf (to) + 0.1f, true);
        g.setColour (c); g.strokePath (a, PathStrokeType (2.0f));
        g.setFont (font (9.5f, true));
        g.drawText (text, Rectangle<float> (110, 12).withCentre (mc.getPointOnCircumference (122, textAngle)), Justification::centred);
    };
    arc (0, 3, Col::legend, "REPEAT", angleOf (0) + 0.75f);
    arc (4, 10, Col::accent, "REPEAT + REVERB", angleOf (7));
    arc (11, 11, Col::amber, "REVERB", angleOf (11) - 0.3f);
    g.setColour (Col::legendDim);
    g.setFont (font (10.5f, true));
    g.drawText ("MODE SELECTOR", Rectangle<float> (140, 14).withCentre ({ mc.x, mc.y + 82 }), Justification::centred);

    // Extras strip
    auto strip = Rectangle<float> (14, 572, (float) designW - 28, 60);
    g.setColour (Colour (0xff1e1e1e)); g.fillRoundedRectangle (strip, 5);
    g.setColour (Colour (0xff353535)); g.drawRoundedRectangle (strip, 5, 1.0f);
    g.setColour (Col::legendDim);
    g.setFont (font (10.5f, true));
    g.drawText ("PRESET", 36, 588, 100, 30, Justification::centredLeft);
    g.drawText ("TAPE", 430, 588, 60, 30, Justification::centredRight);
    g.setColour (Col::legendDim.withAlpha (0.6f));
    g.setFont (font (10.0f));
    g.drawText ("UNIVERSE EXTRAS  -  not on the original", 950, 588, 230, 30, Justification::centredRight);
}

void UniverseEchoEditor::timerCallback()
{
    const float pk = processor.inputPeak.load();
    const float db = Decibels::gainToDecibels (pk, -60.0f);
    meter.setLevel (db + 12.0f);   // 0 VU = -12 dBFS
    const float lampTarget = pk > 0.84f ? 1.0f : 0.0f;   // around -1.5 dBFS
    const float newLamp = jmax (lampTarget, peakLamp * 0.8f);
    if (std::abs (newLamp - peakLamp) > 0.01f) { peakLamp = newLamp; unit.repaint (160, 380, 60, 50); }
    transport.tick();
    if (presetBox.getSelectedId() != processor.getCurrentProgram() + 1)
        presetBox.setSelectedId (processor.getCurrentProgram() + 1, dontSendNotification);
}
