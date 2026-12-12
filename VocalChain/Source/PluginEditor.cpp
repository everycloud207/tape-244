#include "PluginEditor.h"
#include "Presets.h"

using namespace juce;

namespace Col
{
    const Colour rackTop    { 0xff26231f };
    const Colour rackBottom { 0xff151311 };
    const Colour cream      { 0xffece3cc };
    const Colour creamDim   { 0xffa8a08b };
    const Colour lamp       { 0xffff3b26 };
    const Colour amber      { 0xffffb238 };

    // Module faces
    const Colour neveBlue   { 0xff5a6f86 };
    const Colour pultecGrey { 0xff8798a3 };
    const Colour blackface  { 0xff1b1b1c };
    const Colour optoSilver { 0xffc9c8c2 };
    const Colour rackGrey   { 0xff2e3033 };
    const Colour echoGreen  { 0xff27302a };
    const Colour plateGrey  { 0xff6d776a };

    // Knob caps
    const Colour neveRed  { 0xffc8372d };
    const Colour neveBlueCap { 0xff3f6fa8 };
    const Colour neveGrey { 0xff8a8d8f };
    const Colour black    { 0xff141414 };
    const Colour orange   { 0xffe0702b };
}

static Font font (float h, bool bold = false)
{
    return Font (FontOptions (h, bold ? Font::bold : Font::plain));
}

//==============================================================================
RackLookAndFeel::RackLookAndFeel()
{
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour (ComboBox::backgroundColourId, Colour (0xff0f0e0d));
    setColour (ComboBox::outlineColourId, Colour (0xff4a463f));
    setColour (ComboBox::textColourId, Col::cream);
    setColour (ComboBox::arrowColourId, Col::amber);
    setColour (PopupMenu::backgroundColourId, Colour (0xff1c1a18));
    setColour (PopupMenu::textColourId, Col::cream);
    setColour (PopupMenu::highlightedBackgroundColourId, Col::orange.withAlpha (0.6f));
}

Font RackLookAndFeel::getComboBoxFont (ComboBox&) { return font (15.0f, true); }
Font RackLookAndFeel::getPopupMenuFont() { return font (15.0f); }

Label* RackLookAndFeel::createSliderTextBox (Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (font (11.5f));
    l->setJustificationType (Justification::centred);
    return l;
}

void RackLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h,
                                        float pos, float startAngle, float endAngle, Slider& s)
{
    const String style = s.getProperties().getWithDefault ("knob", "skirt");
    const Colour cap   = Colour ((uint32) (int64) s.getProperties().getWithDefault ("cap", (int64) 0xff141414));
    const Colour tick  = s.findColour (Slider::textBoxTextColourId).withAlpha (0.75f);
    const int steps    = s.getProperties().getWithDefault ("ticks", 11);

    auto bounds = Rectangle<int> (x, y, w, h).toFloat();
    const float size = jmin (bounds.getWidth(), bounds.getHeight());
    const auto c = bounds.getCentre();
    const float R = size * 0.5f;
    const float angle = startAngle + pos * (endAngle - startAngle);

    // Scale ticks
    g.setColour (tick);
    for (int i = 0; i < steps; ++i)
    {
        const float a = startAngle + (endAngle - startAngle) * (float) i / (float) (steps - 1);
        const Point<float> p1 = c.getPointOnCircumference (R * 0.86f, a), p2 = c.getPointOnCircumference (R * 0.98f, a);
        g.drawLine ({ p1, p2 }, (i == 0 || i == steps - 1) ? 1.6f : 1.1f);
    }

    const float kr = R * 0.76f;   // knob radius
    auto circle = [&] (float r) { return Rectangle<float> (r * 2, r * 2).withCentre (c); };

    // Drop shadow
    g.setColour (Colours::black.withAlpha (0.45f));
    g.fillEllipse (circle (kr).translated (1.5f, 3.0f));

    if (style == "chicken")
    {
        // Bakelite chicken-head pointer knob
        g.setColour (Colour (0xff0c0c0c));
        g.fillEllipse (circle (kr * 0.78f));
        Path head;
        head.addRoundedRectangle (-kr * 0.30f, -kr * 1.02f, kr * 0.60f, kr * 1.55f, kr * 0.28f);
        head.addEllipse (-kr * 0.52f, -kr * 0.52f, kr * 1.04f, kr * 1.04f);
        g.setColour (Colour (0xff111111));
        g.fillPath (head, AffineTransform::rotation (angle).translated (c));
        ColourGradient sheen (Colours::white.withAlpha (0.22f), c.x - kr * 0.5f, c.y - kr * 0.6f,
                              Colours::transparentWhite, c.x + kr * 0.3f, c.y + kr * 0.4f, true);
        g.setGradientFill (sheen);
        g.fillPath (head, AffineTransform::rotation (angle).translated (c));
        Path line;
        line.addRoundedRectangle (-1.2f, -kr * 0.98f, 2.4f, kr * 0.55f, 1.2f);
        g.setColour (Colour (0xfff2efe6));
        g.fillPath (line, AffineTransform::rotation (angle).translated (c));
        return;
    }

    if (style == "neve")
    {
        // Grey knurled skirt + coloured cap
        ColourGradient skirt (Colour (0xff555758), c.x, c.y - kr, Colour (0xff232425), c.x, c.y + kr, false);
        g.setGradientFill (skirt);
        g.fillEllipse (circle (kr));
        g.setColour (Colours::black.withAlpha (0.35f));
        for (int i = 0; i < 36; ++i)
        {
            const float a = MathConstants<float>::twoPi * (float) i / 36.0f;
            g.drawLine ({ c.getPointOnCircumference (kr * 0.86f, a), c.getPointOnCircumference (kr, a) }, 1.0f);
        }
        const float cr = kr * 0.68f;
        ColourGradient capG (cap.brighter (0.45f), c.x - cr * 0.6f, c.y - cr * 0.7f, cap.darker (0.6f), c.x + cr * 0.6f, c.y + cr * 0.8f, true);
        g.setGradientFill (capG);
        g.fillEllipse (circle (cr));
        g.setColour (Colours::white.withAlpha (0.9f));
        g.drawLine ({ c.getPointOnCircumference (kr * 0.25f, angle), c.getPointOnCircumference (kr * 0.97f, angle) }, 2.4f);
        return;
    }

    if (style == "fet")
    {
        // Small black knob with a silver centre
        ColourGradient body (Colour (0xff3a3a3a), c.x, c.y - kr, Colour (0xff070707), c.x, c.y + kr, false);
        g.setGradientFill (body);
        g.fillEllipse (circle (kr));
        g.setColour (Colour (0xff606060));
        g.drawEllipse (circle (kr - 0.5f), 1.0f);
        ColourGradient insert (Colour (0xffe6e6e2), c.x - kr * 0.3f, c.y - kr * 0.3f, Colour (0xff7d7d79), c.x + kr * 0.4f, c.y + kr * 0.4f, true);
        g.setGradientFill (insert);
        g.fillEllipse (circle (kr * 0.38f));
        g.setColour (Colours::white);
        g.drawLine ({ c.getPointOnCircumference (kr * 0.48f, angle), c.getPointOnCircumference (kr * 0.95f, angle) }, 2.2f);
        return;
    }

    // "skirt": metal skirt with a coloured cap (echo / plate / de-esser)
    ColourGradient metal (Colour (0xffd9d9d5), c.x - kr, c.y - kr, Colour (0xff6d6d6a), c.x + kr, c.y + kr, false);
    g.setGradientFill (metal);
    g.fillEllipse (circle (kr));
    const float cr = kr * 0.72f;
    ColourGradient capG (cap.brighter (0.35f), c.x, c.y - cr, cap.darker (0.5f), c.x, c.y + cr, false);
    g.setGradientFill (capG);
    g.fillEllipse (circle (cr));
    g.setColour (Colours::white.withAlpha (0.12f));
    g.drawEllipse (circle (cr - 0.5f), 1.0f);
    g.setColour (Colours::white);
    g.drawLine ({ c.getPointOnCircumference (kr * 0.30f, angle), c.getPointOnCircumference (kr * 0.98f, angle) }, 2.2f);
}

void RackLookAndFeel::drawToggleButton (Graphics& g, ToggleButton& b, bool highlighted, bool)
{
    const bool on = b.getToggleState();
    auto r = b.getLocalBounds().toFloat();

    if (b.getProperties().getWithDefault ("power", false))
    {
        // Jewel pilot lamp in a chrome bezel
        auto lamp = Rectangle<float> (18, 18).withCentre (r.getCentre());
        g.setColour (Colour (0xffbdbdb8)); g.fillEllipse (lamp.expanded (3.0f));
        g.setColour (Colour (0xff3c3c3a)); g.fillEllipse (lamp.expanded (1.0f));
        if (on)
        {
            g.setColour (Col::lamp.withAlpha (0.35f)); g.fillEllipse (lamp.expanded (7.0f));
            ColourGradient jewel (Colour (0xffffd0b0), lamp.getCentreX() - 3, lamp.getCentreY() - 4, Col::lamp, lamp.getCentreX() + 4, lamp.getCentreY() + 5, true);
            g.setGradientFill (jewel);
        }
        else
            g.setColour (Col::lamp.darker (2.2f));
        g.fillEllipse (lamp);
        if (highlighted) { g.setColour (Colours::white.withAlpha (0.15f)); g.fillEllipse (lamp); }
        return;
    }

    // LED + caption
    auto led = Rectangle<float> (10, 10).withCentre ({ r.getX() + 9.0f, r.getCentreY() });
    if (on) { g.setColour (Col::amber.withAlpha (0.35f)); g.fillEllipse (led.expanded (4.0f)); }
    g.setColour (on ? Col::amber : Col::amber.darker (2.6f));
    g.fillEllipse (led);
    g.setColour (b.findColour (ToggleButton::textColourId));
    g.setFont (font (12.0f, true));
    g.drawText (b.getButtonText(), r.withTrimmedLeft (20), Justification::centredLeft);
}

void RackLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    auto base = b.findColour (on ? TextButton::buttonOnColourId : TextButton::buttonColourId);
    if (down) base = base.darker (0.2f); else if (highlighted) base = base.brighter (0.08f);
    g.setColour (Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (r.translated (0, 1.5f), 2.5f);
    ColourGradient grad (base.brighter (0.25f), r.getX(), r.getY(), base.darker (0.25f), r.getX(), r.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (r, 2.5f);
    g.setColour (Colours::black.withAlpha (0.4f));
    g.drawRoundedRectangle (r, 2.5f, 1.0f);
}

void RackLookAndFeel::drawButtonText (Graphics& g, TextButton& b, bool, bool)
{
    g.setColour (b.findColour (b.getToggleState() ? TextButton::textColourOnId : TextButton::textColourOffId));
    g.setFont (font (12.0f, true));
    g.drawText (b.getButtonText(), b.getLocalBounds(), Justification::centred);
}

//==============================================================================
float VUMeter::vuToPos (float db)
{
    // VU scales are linear in voltage
    const float lo = std::pow (10.0f, -20.0f / 20.0f), hi = std::pow (10.0f, 3.0f / 20.0f);
    return jlimit (0.0f, 1.05f, (std::pow (10.0f, jlimit (-30.0f, 6.0f, db) / 20.0f) - lo) / (hi - lo));
}

void VUMeter::setLevel (float vuDb)
{
    // ~300 ms ballistics at 30 Hz updates
    const float next = shown + (vuDb - shown) * 0.28f;
    if (std::abs (next - shown) > 0.01f) { shown = next; repaint(); }
}

void VUMeter::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (Colour (0xff0d0d0d));
    g.fillRoundedRectangle (r, 4.0f);
    auto face = r.reduced (4.0f);
    ColourGradient lit (faceColour.brighter (0.15f), face.getCentreX(), face.getY(), faceColour.darker (0.15f), face.getCentreX(), face.getBottom(), false);
    g.setGradientFill (lit);
    g.fillRoundedRectangle (face, 3.0f);

    const Point<float> pivot (face.getCentreX(), face.getBottom() + face.getHeight() * 0.55f);
    const float radius = face.getHeight() * 1.22f;
    const float a0 = -0.80f, a1 = 0.80f;
    auto angleFor = [&] (float db) { return a0 + (a1 - a0) * vuToPos (db); };

    // Red zone
    Path red;
    red.addCentredArc (pivot.x, pivot.y, radius * 0.86f, radius * 0.86f, 0, angleFor (0), angleFor (3), true);
    g.setColour (Colour (0xffc0281c));
    g.strokePath (red, PathStrokeType (4.0f));
    Path black;
    black.addCentredArc (pivot.x, pivot.y, radius * 0.86f, radius * 0.86f, 0, angleFor (-20), angleFor (0), true);
    g.setColour (Colour (0xff1e1c18));
    g.strokePath (black, PathStrokeType (1.2f));

    g.setFont (font (9.5f));
    for (float db : { -20.0f, -10.0f, -7.0f, -5.0f, -3.0f, -2.0f, -1.0f, 0.0f, 1.0f, 2.0f, 3.0f })
    {
        const float a = angleFor (db);
        g.setColour (db > 0 ? Colour (0xffc0281c) : Colour (0xff1e1c18));
        g.drawLine ({ pivot.getPointOnCircumference (radius * 0.86f, a), pivot.getPointOnCircumference (radius * 0.93f, a) }, 1.2f);
        if (db == -20 || db == -10 || db == -5 || db == -3 || db == 0 || db == 3)
        {
            const auto t = pivot.getPointOnCircumference (radius * 1.01f, a);
            g.drawText (db > 0 ? "+" + String ((int) db) : String ((int) std::abs (db)),
                        Rectangle<float> (24, 12).withCentre (t), Justification::centred);
        }
    }

    g.setColour (Colour (0xff1e1c18));
    g.setFont (font (13.0f, true));
    g.drawText ("VU", face.withTrimmedTop (face.getHeight() * 0.48f).withHeight (16), Justification::centred);
    g.setFont (font (9.0f));
    g.drawText (label, face.withTrimmedTop (face.getHeight() * 0.68f).withHeight (12), Justification::centred);

    // Needle, clipped to the face
    g.saveState();
    g.reduceClipRegion (face.toNearestInt());
    const float a = angleFor (shown);
    g.setColour (Colour (0xff111111));
    g.drawLine ({ pivot.getPointOnCircumference (radius * 0.45f, a), pivot.getPointOnCircumference (radius * 0.98f, a) }, 1.6f);
    g.restoreState();

    // Glass
    g.setColour (Colours::white.withAlpha (0.07f));
    g.fillRoundedRectangle (face.withHeight (face.getHeight() * 0.4f), 3.0f);
}

void LedLadder::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    const int n = 10;
    const float w = r.getWidth() / (float) n;
    for (int i = 0; i < n; ++i)
    {
        const float thresh = 1.0f + (float) i * 2.0f;   // 1, 3, 5 ... 19 dB
        const bool lit = gr >= thresh;
        auto cell = Rectangle<float> (r.getX() + (float) i * w + 2, r.getY(), w - 4, r.getHeight());
        const Colour c = i < 5 ? Colour (0xff3fd16b) : (i < 8 ? Col::amber : Col::lamp);
        if (lit) { g.setColour (c.withAlpha (0.3f)); g.fillRoundedRectangle (cell.expanded (2), 3); }
        g.setColour (lit ? c : c.darker (2.6f));
        g.fillRoundedRectangle (cell, 2);
    }
}

//==============================================================================
ChoiceButtons::ChoiceButtons (RangedAudioParameter& param, StringArray labels, bool isVertical,
                              Colour off, Colour on, Colour textOff, Colour textOn)
    : attachment (param, [this] (float v)
                  {
                      const int idx = roundToInt (v);
                      for (int i = 0; i < buttons.size(); ++i)
                          buttons[i]->setToggleState (i == idx, dontSendNotification);
                  }),
      vertical (isVertical)
{
    for (int i = 0; i < labels.size(); ++i)
    {
        auto* b = buttons.add (new TextButton (labels[i]));
        b->setClickingTogglesState (false);
        b->setColour (TextButton::buttonColourId, off);
        b->setColour (TextButton::buttonOnColourId, on);
        b->setColour (TextButton::textColourOffId, textOff);
        b->setColour (TextButton::textColourOnId, textOn);
        b->onClick = [this, i] { attachment.setValueAsCompleteGesture ((float) i); };
        addAndMakeVisible (b);
    }
    attachment.sendInitialUpdate();
}

void ChoiceButtons::resized()
{
    auto r = getLocalBounds();
    const int n = buttons.size();
    for (int i = 0; i < n; ++i)
    {
        if (vertical) buttons[i]->setBounds (r.removeFromTop (getHeight() / n).reduced (1, 2));
        else          buttons[i]->setBounds (r.removeFromLeft (getWidth() / n).reduced (2, 0));
    }
}

void HeadsDisplay::paint (Graphics& g)
{
    static constexpr bool modes[7][3] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 }, { 0, 1, 1 }, { 1, 0, 1 }, { 1, 1, 0 }, { 1, 1, 1 } };
    const int m = jlimit (0, 6, roundToInt (mode.load()));
    auto r = getLocalBounds().toFloat();
    g.setColour (Col::creamDim);
    g.setFont (font (10.0f, true));
    g.drawText ("HEADS", r.removeFromTop (13), Justification::centred);
    const float w = r.getWidth() / 3.0f;
    for (int h = 0; h < 3; ++h)
    {
        auto cell = Rectangle<float> (r.getX() + w * (float) h, r.getY(), w, r.getHeight()).reduced (5, 2);
        const bool on = modes[m][h];
        g.setColour (on ? Col::amber : Colour (0xff3a3832));
        g.fillRoundedRectangle (cell, 3);
        g.setColour (on ? Colours::black : Col::creamDim);
        g.drawText (String (h + 1), cell, Justification::centred);
    }
}

//==============================================================================
ModulePanel::ModulePanel (Style s, AudioProcessorValueTreeState& state, const char* powerParam)
    : style (std::move (s)), powerAttachment (state, powerParam, power)
{
    power.getProperties().set ("power", true);
    power.setTooltip ("Module on/off");
    addAndMakeVisible (power);
}

void ModulePanel::resized() { power.setBounds (getWidth() - 40, 4, 32, 32); }

void ModulePanel::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();

    g.setColour (Colours::black.withAlpha (0.6f));
    g.fillRoundedRectangle (r.translated (0, 3), 6.0f);

    ColourGradient faceG (style.face.brighter (0.06f), 0, 0, style.faceDark, 0, r.getHeight(), false);
    g.setGradientFill (faceG);
    g.fillRoundedRectangle (r, 6.0f);

    if (style.brushed)
    {
        Random rnd (7);
        for (int y = 0; y < getHeight(); y += 2)
        {
            g.setColour (Colours::white.withAlpha (0.015f + 0.025f * rnd.nextFloat()));
            g.drawHorizontalLine (y, 4.0f, r.getRight() - 4.0f);
        }
    }

    // Rack screws
    for (auto p : { Point<float> (12, 12), Point<float> (r.getRight() - 12, r.getBottom() - 12),
                    Point<float> (12, r.getBottom() - 12) })
    {
        g.setColour (Colour (0xff9a9a96)); g.fillEllipse (Rectangle<float> (9, 9).withCentre (p));
        g.setColour (Colour (0xff3a3a38)); g.drawLine (p.x - 3, p.y - 1.5f, p.x + 3, p.y + 1.5f, 1.2f);
    }

    g.setColour (style.text);
    g.setFont (font (17.0f, true));
    g.drawText (style.name, 24, 6, getWidth() - 70, 20, Justification::centredLeft);
    g.setColour (style.text.withAlpha (0.65f));
    g.setFont (font (10.5f));
    g.drawText (style.caption.toUpperCase(), 24, 24, getWidth() - 70, 12, Justification::centredLeft);

    g.setColour (style.accent);
    g.fillRect (24.0f, 38.0f, r.getWidth() - 48.0f, 1.5f);

    g.setColour (Colours::white.withAlpha (0.08f));
    g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);
}

//==============================================================================
VocalChainEditor::Knob& VocalChainEditor::addKnob (Component& parent, const char* paramId, const String& name,
                                                   const String& style, Colour cap, Colour textColour,
                                                   int cx, int cy, int d)
{
    auto k = std::make_unique<Knob>();
    auto& s = k->slider;
    s.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    s.setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    s.setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    s.setColour (Slider::textBoxHighlightColourId, Col::orange.withAlpha (0.4f));
    s.setTextBoxStyle (Slider::TextBoxBelow, true, d + 30, 15);
    s.setColour (Slider::textBoxTextColourId, textColour);
    s.getProperties().set ("knob", style);
    s.getProperties().set ("cap", (int64) cap.getARGB());
    if (auto* choice = dynamic_cast<AudioParameterChoice*> (processor.apvts.getParameter (paramId)))
        s.getProperties().set ("ticks", choice->choices.size());
    s.setBounds (cx - d / 2 - 15, cy - d / 2, d + 30, d + 17);
    parent.addAndMakeVisible (s);
    k->attachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, paramId, s);

    k->label.setText (name, dontSendNotification);
    k->label.setFont (font (11.5f, true));
    k->label.setColour (Label::textColourId, textColour);
    k->label.setJustificationType (Justification::centred);
    k->label.setBounds (cx - 55, cy - d / 2 - 17, 110, 15);
    k->label.setInterceptsMouseClicks (false, false);
    parent.addAndMakeVisible (k->label);

    knobs.push_back (std::move (k));
    return *knobs.back();
}

VocalChainEditor::VocalChainEditor (VocalChainProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&lnf);
    rack.setSize (designW, designH);
    rack.painter = [this] (Graphics& g) { paintRack (g); };
    addAndMakeVisible (rack);

    auto& state = processor.apvts;
    auto makePanel = [&] (ModulePanel::Style st, const char* powerId, int x, int y, int w, int h) -> ModulePanel&
    {
        auto panel = std::make_unique<ModulePanel> (std::move (st), state, powerId);
        panel->setBounds (x, y, w, h);
        rack.addAndMakeVisible (*panel);
        panels.push_back (std::move (panel));
        return *panels.back();
    };

    const int row1 = 84, row2 = 400, H = 306;
    const Colour white { 0xfff4f1ea }, ink { 0xff1d1c1a };

    // ---- 1. Preamp 73
    {
        auto& pn = makePanel ({ Col::neveBlue, Col::neveBlue.darker (0.35f), white, Col::neveRed,
                                "PREAMP 73", "Class-A mic pre", false }, PID::preOn, 12, row1, 230, H);
        addKnob (pn, PID::preDrive, "GAIN", "neve", Col::neveRed, white, 115, 122, 100);
        addKnob (pn, PID::preHpf,   "HIGH PASS", "neve", Col::neveBlueCap, white, 62, 245, 58);
        addKnob (pn, PID::preOut,   "OUTPUT", "neve", Col::neveGrey, white, 168, 245, 58);
    }

    // ---- 2. Program EQ
    {
        auto& pn = makePanel ({ Col::pultecGrey, Col::pultecGrey.darker (0.3f), white, Colour (0xff1d2a33),
                                "PROGRAM EQ", "Passive tube program equaliser  +  mid dip", true }, PID::eqOn, 250, row1, 420, H);
        const int xs[5] = { 50, 130, 210, 290, 370 };
        addKnob (pn, PID::eqLowBoost,  "LOW BOOST", "chicken", Col::black, white, xs[0], 112, 56);
        addKnob (pn, PID::eqLowFreq,   "CPS",       "chicken", Col::black, white, xs[1], 112, 56);
        addKnob (pn, PID::eqLowAtten,  "LOW ATTEN", "chicken", Col::black, white, xs[2], 112, 56);
        addKnob (pn, PID::eqHighFreq,  "KCS",       "chicken", Col::black, white, xs[3], 112, 56);
        addKnob (pn, PID::eqHighBoost, "HIGH BOOST","chicken", Col::black, white, xs[4], 112, 56);
        addKnob (pn, PID::eqBandwidth, "BANDWIDTH", "chicken", Col::black, white, xs[0], 238, 56);
        addKnob (pn, PID::eqAttenFreq, "ATTEN SEL", "chicken", Col::black, white, xs[1], 238, 56);
        addKnob (pn, PID::eqHighAtten, "HIGH ATTEN","chicken", Col::black, white, xs[2], 238, 56);
        addKnob (pn, PID::eqDipFreq,   "DIP FREQ",  "chicken", Col::black, white, xs[3], 238, 56);
        addKnob (pn, PID::eqDip,       "DIP",       "chicken", Col::black, white, xs[4], 238, 56);
    }

    // ---- 3. FET 76
    {
        auto& pn = makePanel ({ Col::blackface, Colour (0xff0e0e0f), white, Colour (0xff8a8a86),
                                "FET 76", "Limiting amplifier", false }, PID::fetOn, 678, row1, 250, H);
        auto meter = std::make_unique<VUMeter> (Colour (0xfff0e2b4), "GAIN REDUCTION");
        meter->setBounds (35, 46, 180, 74);
        pn.addAndMakeVisible (*meter);
        fetMeter = meter.get();
        extras.push_back (std::move (meter));

        addKnob (pn, PID::fetIn,      "INPUT",   "fet", Col::black, white, 38, 170, 46);
        addKnob (pn, PID::fetOut,     "OUTPUT",  "fet", Col::black, white, 96, 170, 46);
        addKnob (pn, PID::fetAttack,  "ATTACK",  "fet", Col::black, white, 154, 170, 46);
        addKnob (pn, PID::fetRelease, "RELEASE", "fet", Col::black, white, 212, 170, 46);

        auto ratioLabel = std::make_unique<Label> ("", "RATIO");
        ratioLabel->setFont (font (11.0f, true));
        ratioLabel->setColour (Label::textColourId, white);
        ratioLabel->setJustificationType (Justification::centred);
        ratioLabel->setBounds (0, 222, 250, 14);
        pn.addAndMakeVisible (*ratioLabel);
        extras.push_back (std::move (ratioLabel));

        auto ratio = std::make_unique<ChoiceButtons> (*state.getParameter (PID::fetRatio), StringArray { "4", "8", "12", "20", "ALL" }, false,
                                                     Colour (0xffd8d6cf), Colour (0xfffff3d0), ink, Colour (0xffb0231a));
        ratio->setBounds (20, 240, 210, 28);
        pn.addAndMakeVisible (*ratio);
        extras.push_back (std::move (ratio));
    }

    // ---- 4. Opto 2A
    {
        auto& pn = makePanel ({ Col::optoSilver, Col::optoSilver.darker (0.25f), ink, Colour (0xff1d1c1a),
                                "OPTO 2A", "Leveling amplifier", true }, PID::laOn, 936, row1, 252, H);
        auto meter = std::make_unique<VUMeter> (Colour (0xfff0e2b4), "OPTO 2A");
        meter->setBounds (30, 46, 192, 86);
        pn.addAndMakeVisible (*meter);
        optoMeter = meter.get();
        extras.push_back (std::move (meter));

        addKnob (pn, PID::laGain, "GAIN",            "chicken", Col::black, ink, 62, 192, 68);
        addKnob (pn, PID::laPeak, "PEAK REDUCTION",  "chicken", Col::black, ink, 190, 192, 68);

        auto mode = std::make_unique<ChoiceButtons> (*state.getParameter (PID::laMode), StringArray { "COMP", "LIMIT" }, true,
                                                    Colour (0xff2a2927), Colour (0xff2a2927), Col::creamDim, Col::amber);
        mode->setBounds (100, 168, 52, 52);
        pn.addAndMakeVisible (*mode);
        extras.push_back (std::move (mode));

        auto meterSel = std::make_unique<ChoiceButtons> (*state.getParameter (PID::laMeter), StringArray { "GR", "+4", "+10" }, false,
                                                        Colour (0xff2a2927), Colour (0xff2a2927), Col::creamDim, Col::amber);
        meterSel->setBounds (66, 260, 120, 24);
        pn.addAndMakeVisible (*meterSel);
        extras.push_back (std::move (meterSel));
    }

    // ---- 5. De-esser
    {
        auto& pn = makePanel ({ Col::rackGrey, Colour (0xff1b1c1e), Col::cream, Col::orange,
                                "DE-ESSER", "Sibilance controller", false }, PID::dsOn, 12, row2, 250, H);
        addKnob (pn, PID::dsFreq,   "FREQUENCY", "skirt", Col::orange, Col::cream, 48, 106, 52);
        addKnob (pn, PID::dsThresh, "THRESHOLD", "skirt", Col::black,  Col::cream, 125, 106, 52);
        addKnob (pn, PID::dsRange,  "RANGE",     "skirt", Col::black,  Col::cream, 202, 106, 52);

        auto grLabel = std::make_unique<Label> ("", "GAIN REDUCTION");
        grLabel->setFont (font (10.5f, true));
        grLabel->setColour (Label::textColourId, Col::creamDim);
        grLabel->setJustificationType (Justification::centred);
        grLabel->setBounds (0, 160, 250, 14);
        pn.addAndMakeVisible (*grLabel);
        extras.push_back (std::move (grLabel));

        auto leds = std::make_unique<LedLadder>();
        leds->setBounds (28, 178, 194, 12);
        pn.addAndMakeVisible (*leds);
        deEssLeds = leds.get();
        extras.push_back (std::move (leds));

        auto mode = std::make_unique<ChoiceButtons> (*state.getParameter (PID::dsMode), StringArray { "SPLIT", "WIDE" }, false,
                                                    Colour (0xff141516), Colour (0xff141516), Col::creamDim, Col::amber);
        mode->setBounds (24, 216, 128, 28);
        pn.addAndMakeVisible (*mode);
        extras.push_back (std::move (mode));

        listenButton.setColour (ToggleButton::textColourId, Col::cream);
        listenButton.setBounds (162, 216, 80, 28);
        pn.addAndMakeVisible (listenButton);
        listenAttachment = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (state, PID::dsListen, listenButton);
    }

    // ---- 6. Tape echo
    {
        auto& pn = makePanel ({ Col::echoGreen, Colour (0xff141a16), Col::cream, Colour (0xffb9bcb5),
                                "TAPE ECHO", "Three-head tape loop echo", false }, PID::teOn, 270, row2, 470, H);
        addKnob (pn, PID::teMode, "MODE SELECTOR", "skirt", Col::black, Col::cream, 82, 132, 92);

        auto h = std::make_unique<HeadsDisplay> (*state.getRawParameterValue (PID::teMode));
        h->setBounds (22, 220, 120, 40);
        pn.addAndMakeVisible (*h);
        heads = h.get();
        extras.push_back (std::move (h));

        const Colour green { 0xff3b7d4f };
        addKnob (pn, PID::teRate,      "REPEAT RATE", "skirt", green,           Col::cream, 210, 108, 56);
        addKnob (pn, PID::teIntensity, "INTENSITY",   "skirt", green,           Col::cream, 300, 108, 56);
        addKnob (pn, PID::teVolume,    "ECHO VOLUME", "skirt", Col::neveRed,    Col::cream, 390, 108, 56);
        addKnob (pn, PID::teBass,      "BASS",        "skirt", Col::black,      Col::cream, 210, 230, 56);
        addKnob (pn, PID::teTreble,    "TREBLE",      "skirt", Col::black,      Col::cream, 300, 230, 56);
        addKnob (pn, PID::teWow,       "WOW/FLUTTER", "skirt", Col::black,      Col::cream, 390, 230, 56);
    }

    // ---- 7. Plate 140
    {
        auto& pn = makePanel ({ Col::plateGrey, Col::plateGrey.darker (0.4f), white, Colour (0xff20261f),
                                "PLATE 140", "Steel plate reverb", true }, PID::plOn, 748, row2, 440, H);
        addKnob (pn, PID::plDecay,   "DECAY",     "skirt", Col::black, white, 82, 132, 92);
        addKnob (pn, PID::plPre,     "PRE-DELAY", "skirt", Col::black, white, 200, 108, 56);
        addKnob (pn, PID::plMix,     "MIX",       "skirt", Col::neveRed, white, 290, 108, 56);
        addKnob (pn, PID::plLowCut,  "LOW CUT",   "skirt", Col::black, white, 200, 230, 56);
        addKnob (pn, PID::plHighCut, "HIGH CUT",  "skirt", Col::black, white, 290, 230, 56);
    }

    // ---- Top bar
    addKnob (rack, PID::inTrim,  "INPUT",  "fet", Col::black, Col::creamDim, 790, 40, 38);
    addKnob (rack, PID::outTrim, "OUTPUT", "fet", Col::black, Col::creamDim, 880, 40, 38);
    for (auto& k : { knobs[knobs.size() - 2].get(), knobs.back().get() })
    {
        k->slider.setTextBoxStyle (Slider::NoTextBox, true, 0, 0);
        k->slider.setPopupDisplayEnabled (true, true, this);
        k->slider.setBounds (k->slider.getX(), k->slider.getY(), k->slider.getWidth(), 38);
        k->label.setFont (font (10.0f, true));
    }

    const auto& presets = getFactoryPresets();
    for (int i = 0; i < (int) presets.size(); ++i)
        presetBox.addItem (presets[(size_t) i].name, i + 1);
    presetBox.setSelectedId (processor.getCurrentProgram() + 1, dontSendNotification);
    presetBox.onChange = [this] { processor.setCurrentProgram (presetBox.getSelectedId() - 1); };
    presetBox.setBounds (400, 22, 300, 32);
    rack.addAndMakeVisible (presetBox);

    setResizable (true, true);
    setResizeLimits (designW * 6 / 10, designH * 6 / 10, designW * 3 / 2, designH * 3 / 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) designW / (double) designH);
    setSize (designW * 85 / 100, designH * 85 / 100);

    startTimerHz (30);
}

VocalChainEditor::~VocalChainEditor()
{
    setLookAndFeel (nullptr);
}

void VocalChainEditor::paint (Graphics& g) { g.fillAll (Col::rackBottom); }

void VocalChainEditor::resized()
{
    rack.setTransform (AffineTransform::scale ((float) getWidth() / (float) designW));
}

void VocalChainEditor::paintRack (Graphics& g)
{
    ColourGradient bg (Col::rackTop, 0, 0, Col::rackBottom, 0, (float) designH, false);
    g.setGradientFill (bg);
    g.fillAll();

    // Rack rails
    for (int y : { 74, 390 })
    {
        g.setColour (Colour (0xff0b0a09)); g.fillRect (0, y, designW, 6);
        g.setColour (Colour (0xff3a3631)); g.drawHorizontalLine (y, 0, (float) designW);
    }

    // Title
    g.setColour (Col::cream);
    g.setFont (font (30.0f, true));
    g.drawText ("VOCAL CHAIN", 24, 14, 300, 34, Justification::centredLeft);
    g.setColour (Col::orange);
    g.setFont (font (11.0f, true));
    g.drawText ("PRE  >  EQ  >  FET  >  OPTO  >  DE-ESS  >  ECHO  >  PLATE", 24, 48, 360, 14, Justification::centredLeft);

    g.setColour (Col::creamDim);
    g.setFont (font (10.0f, true));
    g.drawText ("PRESET", 400, 6, 300, 14, Justification::centredLeft);

    // Output meter
    auto area = outMeterArea.toFloat();
    g.setColour (Col::creamDim);
    g.drawText ("OUT", area.getX() - 34, area.getY(), 30, area.getHeight(), Justification::centredRight);
    auto bar = [&] (Rectangle<float> r, float peak)
    {
        g.setColour (Colour (0xff0b0a09));
        g.fillRoundedRectangle (r, 2);
        const float db = Decibels::gainToDecibels (peak, -60.0f);
        const float frac = jlimit (0.0f, 1.0f, (db + 60.0f) / 63.0f);
        auto lit = r.reduced (2).withWidth ((r.getWidth() - 4) * frac);
        ColourGradient grad (Colour (0xff3fd16b), r.getX(), 0, Col::lamp, r.getRight(), 0, false);
        grad.addColour (0.80, Col::amber);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (lit, 1.5f);
    };
    bar (area.withHeight (15), outL);
    bar (area.withTrimmedTop (19), outR);
    g.setColour (Col::creamDim.withAlpha (0.6f));
    g.setFont (font (9.0f));
    for (int db : { -48, -24, -12, -6, 0 })
    {
        const float x = area.getX() + 2 + (area.getWidth() - 4) * (db + 60.0f) / 63.0f;
        g.drawVerticalLine ((int) x, area.getY() - 4, area.getY() - 1);
    }
}

void VocalChainEditor::timerCallback()
{
    fetMeter->setLevel (-processor.fetGR.load());

    const int meterMode = roundToInt (processor.apvts.getRawParameterValue (PID::laMeter)->load());
    if (meterMode == 0) optoMeter->setLevel (-processor.optoGR.load());
    else                optoMeter->setLevel (processor.optoOutDb.load() + (meterMode == 1 ? 18.0f : 12.0f));

    deEssLeds->setGR (processor.deEssGR.load());

    const int m = roundToInt (heads->mode.load());
    if (m != heads->lastMode) { heads->lastMode = m; heads->repaint(); }

    if (presetBox.getSelectedId() != processor.getCurrentProgram() + 1)
        presetBox.setSelectedId (processor.getCurrentProgram() + 1, dontSendNotification);

    const float l = processor.outPeakL.load(), r = processor.outPeakR.load();
    if (std::abs (l - outL) > 1.0e-4f || std::abs (r - outR) > 1.0e-4f)
    {
        outL = l; outR = r;
        rack.repaint (outMeterArea.expanded (40, 4));
    }
}
