#include "Widgets.h"

using namespace juce;

// ============================================================================
PortaLookAndFeel::PortaLookAndFeel()
{
    setColour (ComboBox::backgroundColourId, Look::slot);
    setColour (ComboBox::textColourId, Look::silk);
    setColour (ComboBox::outlineColourId, Look::bodyDark);
    setColour (ComboBox::arrowColourId, Look::silkDim);
    setColour (PopupMenu::backgroundColourId, Look::panel);
    setColour (PopupMenu::textColourId, Look::silk);
    setColour (PopupMenu::highlightedBackgroundColourId, Look::accent);
    setColour (Label::textColourId, Look::silk);
    setColour (TextButton::textColourOffId, Look::silk);
    setColour (TextButton::textColourOnId, Look::silk);
    setColour (Slider::textBoxTextColourId, Look::silk);
    setColour (ResizableWindow::backgroundColourId, Look::body);
    setColour (AlertWindow::backgroundColourId, Look::panel);
    setColour (AlertWindow::textColourId, Look::silk);
}

void PortaLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                         float startAngle, float endAngle, Slider& s)
{
    auto b = Rectangle<int> (x, y, w, h).toFloat().reduced (3.0f);
    const float r = jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);

    // printed scale ticks
    g.setColour (Look::silkDim);
    for (int i = 0; i <= 10; ++i)
    {
        const float a = startAngle + (float) i / 10.0f * (endAngle - startAngle);
        const Point<float> p1 = c.getPointOnCircumference (r, a), p2 = c.getPointOnCircumference (r - 3.0f, a);
        g.drawLine ({ p1, p2 }, i == 0 || i == 5 || i == 10 ? 1.4f : 0.8f);
    }

    // skirt
    const float skirt = r - 5.0f;
    g.setColour (Colour (0xff141415));
    g.fillEllipse (Rectangle<float> (skirt * 2, skirt * 2).withCentre (c));

    // coloured cap
    const float cap = skirt * 0.78f;
    const auto capColour = s.findColour (Slider::thumbColourId);
    g.setGradientFill (ColourGradient (capColour.brighter (0.4f), c.x - cap * 0.5f, c.y - cap * 0.6f,
                                       capColour.darker (0.5f), c.x + cap * 0.6f, c.y + cap * 0.8f, true));
    g.fillEllipse (Rectangle<float> (cap * 2, cap * 2).withCentre (c));

    // pointer line
    Path ptr;
    ptr.addRoundedRectangle (-1.3f, -skirt, 2.6f, skirt * 0.6f, 1.2f);
    g.setColour (Look::silk);
    g.fillPath (ptr, AffineTransform::rotation (angle).translated (c));
}

void PortaLookAndFeel::drawLinearSlider (Graphics& g, int x, int y, int w, int h, float sliderPos,
                                         float, float, Slider::SliderStyle, Slider&)
{
    auto b = Rectangle<int> (x, y, w, h).toFloat();
    const float cx = b.getCentreX();

    // scale marks (dB): +10 at the top, 0 at 3/4 of travel
    g.setColour (Look::silkDim);
    g.setFont (FontOptions (9.0f));
    const float top = b.getY() + 8.0f, bottom = b.getBottom() - 8.0f;
    auto yFor = [&] (float norm) { return bottom - norm * (bottom - top); };
    const std::pair<float, const char*> marks[] = { { 1.0f, "10" }, { 0.875f, "5" }, { 0.75f, "0" }, { 0.625f, "5" },
                                                    { 0.5f, "10" }, { 0.25f, "20" }, { 0.0f, "" } };
    for (auto& [norm, txt] : marks)
    {
        const float yy = yFor (norm);
        g.drawHorizontalLine ((int) yy, cx - 16.0f, cx - 7.0f);
        g.drawHorizontalLine ((int) yy, cx + 7.0f, cx + 16.0f);
        g.drawText (txt, Rectangle<float> (cx + 17.0f, yy - 6.0f, 20.0f, 12.0f), Justification::centredLeft);
    }

    // slot
    g.setColour (Look::slot);
    g.fillRoundedRectangle (Rectangle<float> (cx - 2.5f, top - 4.0f, 5.0f, bottom - top + 8.0f), 2.0f);

    // cap
    auto capR = Rectangle<float> (30.0f, 18.0f).withCentre ({ cx, sliderPos });
    g.setColour (Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (capR.translated (0.0f, 2.0f), 3.0f);
    g.setGradientFill (ColourGradient (Look::silver, capR.getX(), capR.getY(), Look::silverDk, capR.getX(), capR.getBottom(), false));
    g.fillRoundedRectangle (capR, 3.0f);
    g.setColour (Colour (0xff1a1a1a));
    g.drawHorizontalLine ((int) capR.getCentreY(), capR.getX() + 3.0f, capR.getRight() - 3.0f);
}

void PortaLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.5f);
    g.setColour (Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (r.translated (0.0f, 2.0f), 4.0f);
    auto top = b.getToggleState() ? Look::silverDk : Look::silver;
    if (over) top = top.brighter (0.08f);
    if (down) r = r.translated (0.0f, 1.5f);
    g.setGradientFill (ColourGradient (top, r.getX(), r.getY(), top.darker (0.35f), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 4.0f);
}

void PortaLookAndFeel::drawButtonText (Graphics& g, TextButton& b, bool, bool down)
{
    g.setColour (Colour (0xff1b1b1c));
    g.setFont (getTextButtonFont (b, b.getHeight()));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().translated (0, down ? 1 : 0).reduced (4), Justification::centred, 2);
}

void PortaLookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox&)
{
    auto r = Rectangle<int> (w, h).toFloat().reduced (0.5f);
    g.setColour (Look::slot);
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (Look::bodyDark.brighter (0.2f));
    g.drawRoundedRectangle (r, 3.0f, 1.0f);
    Path arrow;
    arrow.addTriangle ((float) w - 14.0f, (float) h * 0.42f, (float) w - 6.0f, (float) h * 0.42f, (float) w - 10.0f, (float) h * 0.62f);
    g.setColour (Look::silkDim);
    g.fillPath (arrow);
}

// ============================================================================
SlideSwitch::SlideSwitch (RangedAudioParameter& param, StringArray l, bool vert)
    : labels (std::move (l)), vertical (vert),
      attachment (param, [this] (float v) { index = jlimit (0, labels.size() - 1, roundToInt (v)); repaint(); })
{
    attachment.sendInitialUpdate();
}

Rectangle<float> SlideSwitch::slotBounds() const
{
    auto b = getLocalBounds().toFloat();
    if (vertical) return b.removeFromLeft (22.0f).reduced (3.0f, 2.0f);
    return b.removeFromTop (22.0f).reduced (4.0f, 3.0f);
}

void SlideSwitch::paint (Graphics& g)
{
    const auto slot = slotBounds();
    const int n = labels.size();

    g.setColour (Look::slot);
    g.fillRoundedRectangle (slot, 3.0f);

    Rectangle<float> lever;
    if (vertical)
    {
        const float h = slot.getHeight() / (float) n;
        lever = Rectangle<float> (slot.getX() + 2.0f, slot.getY() + h * (float) index + 2.0f, slot.getWidth() - 4.0f, h - 4.0f);
    }
    else
    {
        const float w = slot.getWidth() / (float) n;
        lever = Rectangle<float> (slot.getX() + w * (float) index + 2.0f, slot.getY() + 2.0f, w - 4.0f, slot.getHeight() - 4.0f);
    }
    g.setGradientFill (ColourGradient (Look::silver, lever.getX(), lever.getY(), Look::silverDk, lever.getX(), lever.getBottom(), false));
    g.fillRoundedRectangle (lever, 2.0f);

    g.setFont (FontOptions (9.5f, Font::bold));
    for (int i = 0; i < n; ++i)
    {
        g.setColour (i == index ? Look::silk : Look::silkDim);
        if (vertical)
        {
            const float h = slot.getHeight() / (float) n;
            g.drawText (labels[i], Rectangle<float> (slot.getRight() + 4.0f, slot.getY() + h * (float) i, 60.0f, h), Justification::centredLeft);
        }
        else
        {
            const float w = slot.getWidth() / (float) n;
            g.drawFittedText (labels[i], Rectangle<float> (slot.getX() + w * (float) i, slot.getBottom() + 2.0f, w, 14.0f).toNearestInt(),
                              Justification::centred, 1, 0.7f);
        }
    }
}

void SlideSwitch::mouseDown (const MouseEvent& e)
{
    const auto slot = slotBounds();
    const int n = labels.size();
    int i = vertical ? (int) ((e.position.y - slot.getY()) / (slot.getHeight() / (float) n))
                     : (int) ((e.position.x - slot.getX()) / (slot.getWidth() / (float) n));
    i = jlimit (0, n - 1, i);
    attachment.setValueAsCompleteGesture ((float) i);
}

// ============================================================================
void LED::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (2.0f);
    const float d = jmin (r.getWidth(), r.getHeight());
    auto dot = Rectangle<float> (d, d).withCentre (r.getCentre());
    if (state)
    {
        g.setColour (colour.withAlpha (0.35f));
        g.fillEllipse (dot.expanded (3.0f));
    }
    g.setColour (state ? colour : colour.darker (2.6f));
    g.fillEllipse (dot);
}

// ============================================================================
void VUMeter::setLevel (float rms, bool showingInput)
{
    const float db = Decibels::gainToDecibels (rms / (0.125f / MathConstants<float>::sqrt2), -40.0f);
    const float target = jlimit (-22.0f, 4.0f, db);
    if (std::abs (target - needleDb) > 0.05f || showingInput != input)
    {
        needleDb = target;
        input = showingInput;
        repaint();
    }
}

void VUMeter::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (2.0f);

    // bezel and backlit face
    g.setColour (Colour (0xff111111));
    g.fillRoundedRectangle (b, 5.0f);
    auto face = b.reduced (5.0f);
    g.setGradientFill (ColourGradient (Colour (0xfff3e2b0), face.getCentreX(), face.getBottom(),
                                       Colour (0xffd9c48c), face.getCentreX(), face.getY(), true));
    g.fillRoundedRectangle (face, 3.0f);

    const Point<float> pivot { face.getCentreX(), face.getBottom() + face.getHeight() * 0.35f };
    const float radius = face.getHeight() * 1.05f;
    const float spread = 0.85f;  // radians either side
    auto fracFor = [] (float db)
    {
        const float lo = Decibels::decibelsToGain (-20.0f), hi = Decibels::decibelsToGain (3.0f);
        return (Decibels::decibelsToGain (db) - lo) / (hi - lo);
    };
    auto angleFor = [&] (float db) { return -spread + jlimit (-0.03f, 1.03f, fracFor (db)) * 2.0f * spread; };

    // scale
    const int marks[] = { -20, -10, -7, -5, -3, -2, -1, 0, 1, 2, 3 };
    g.setFont (FontOptions (8.5f, Font::bold));
    for (int m : marks)
    {
        const float a = angleFor ((float) m);
        g.setColour (m > 0 ? Colour (0xffc0281e) : Colour (0xff222222));
        const auto p1 = pivot.getPointOnCircumference (radius, a);
        const auto p2 = pivot.getPointOnCircumference (radius - 6.0f, a);
        g.drawLine ({ p1, p2 }, 1.2f);
        if (m == -20 || m == -10 || m == -5 || m == -3 || m == 0 || m == 3)
        {
            const auto tp = pivot.getPointOnCircumference (radius - 14.0f, a);
            g.drawText (m > 0 ? "+" + String (m) : String (std::abs (m)),
                        Rectangle<float> (24.0f, 10.0f).withCentre (tp), Justification::centred);
        }
    }
    // red arc
    Path red;
    red.addCentredArc (pivot.x, pivot.y, radius, radius, 0.0f, angleFor (0.0f), angleFor (3.0f), true);
    g.setColour (Colour (0xffc0281e));
    g.strokePath (red, PathStrokeType (3.0f));

    g.setColour (Colour (0xff333333));
    g.setFont (FontOptions (10.0f, Font::bold));
    g.drawText ("VU", face.withTrimmedTop (face.getHeight() * 0.60f).withHeight (12.0f), Justification::centred);
    g.setFont (FontOptions (9.0f));
    const String which = input ? (num == 1 || num == 3 ? "BUSS L > " : "BUSS R > ") : "TRACK ";
    g.setColour (input ? Colour (0xffc0281e) : Colour (0xff333333));
    g.drawText (which + String (num), face.withTrimmedTop (face.getHeight() * 0.78f).withHeight (12.0f), Justification::centred);

    // needle
    g.saveState();
    g.reduceClipRegion (face.toNearestInt());
    const float a = angleFor (needleDb);
    g.setColour (Colour (0xff1a1a1a));
    g.drawLine ({ pivot, pivot.getPointOnCircumference (radius + 4.0f, a) }, 1.6f);
    g.restoreState();

    // glass glare
    g.setColour (Colours::white.withAlpha (0.08f));
    g.fillRoundedRectangle (face.withHeight (face.getHeight() * 0.35f), 3.0f);
}

// ============================================================================
void CounterDisplay::setTime (double fromZero, double absolute)
{
    // a reel counter: counts take-up spool turns, so it runs faster at the start of the tape
    const double t = std::abs (fromZero);
    int c = (int) std::floor (6.0 * (std::sqrt (400.0 + 40.0 * t) - 20.0));
    if (fromZero < 0) c = 10000 - c;
    c = ((c % 10000) + 10000) % 10000;

    const int secs = (int) absolute;
    const String newClock = String (secs / 60) + ":" + String (secs % 60).paddedLeft ('0', 2);
    if (c != count || newClock != clock) { count = c; clock = newClock; repaint(); }
}

void CounterDisplay::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (Colour (0xff050807));
    g.fillRoundedRectangle (b, 4.0f);
    g.setColour (Look::vfd.withAlpha (0.08f));
    g.setFont (FontOptions (Font::getDefaultMonospacedFontName(), b.getHeight() * 0.62f, Font::bold));
    g.drawText ("8888", b.withTrimmedRight (b.getWidth() * 0.32f), Justification::centred);
    g.setColour (Look::vfd);
    g.drawText (String (count).paddedLeft ('0', 4), b.withTrimmedRight (b.getWidth() * 0.32f), Justification::centred);

    g.setColour (Look::vfd.withAlpha (0.7f));
    g.setFont (FontOptions (12.0f));
    g.drawText (clock, b.removeFromRight (b.getWidth() * 0.32f).reduced (4.0f), Justification::centred);
}

// ============================================================================
void CassetteView::update (double speed, double frac, const String& label, bool recording)
{
    angle += (float) speed * 0.11f;
    angle = std::fmod (angle, MathConstants<float>::twoPi);
    fraction = jlimit (0.0, 1.0, frac);
    stockName = label;
    rec = recording;
    repaint();
}

void CassetteView::paint (Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    g.setColour (Colour (0xff0b0b0b));
    g.fillRoundedRectangle (area, 6.0f);

    auto shell = area.reduced (10.0f, 8.0f);
    g.setColour (Colour (0xff2c2a28));
    g.fillRoundedRectangle (shell, 5.0f);

    auto label = shell.reduced (8.0f, 6.0f).withHeight (shell.getHeight() * 0.66f);
    g.setColour (Look::capCream);
    g.fillRoundedRectangle (label, 3.0f);
    g.setColour (Look::accent);
    g.fillRect (label.withHeight (5.0f).withY (label.getY() + 5.0f));
    g.setColour (Colour (0xff2e2721));
    g.setFont (FontOptions (11.0f, Font::bold));
    g.drawText (stockName, label.withTrimmedTop (12.0f).withHeight (14.0f).reduced (8.0f, 0.0f), Justification::centredLeft);
    g.setFont (FontOptions (10.0f, Font::italic));
    g.drawText ("A", label.withTrimmedTop (12.0f).withHeight (14.0f).reduced (8.0f, 0.0f), Justification::centredRight);

    auto window = label.reduced (label.getWidth() * 0.14f, 0.0f).withTrimmedTop (label.getHeight() * 0.42f).withTrimmedBottom (5.0f);
    g.setColour (Colour (0xff15130f));
    g.fillRoundedRectangle (window, window.getHeight() * 0.5f);

    const float maxR = window.getHeight() * 0.46f, hubR = maxR * 0.42f;
    const Point<float> left  { window.getX() + window.getHeight() * 0.55f, window.getCentreY() };
    const Point<float> right { window.getRight() - window.getHeight() * 0.55f, window.getCentreY() };
    const float leftR  = hubR + (maxR - hubR) * (float) (1.0 - fraction);
    const float rightR = hubR + (maxR - hubR) * (float) fraction;

    g.setColour (Colour (0xff4a3426));
    g.fillEllipse (Rectangle<float> (leftR * 2, leftR * 2).withCentre (left));
    g.fillEllipse (Rectangle<float> (rightR * 2, rightR * 2).withCentre (right));

    for (auto [c, r] : { std::pair { left, leftR }, std::pair { right, rightR } })
    {
        g.setColour (Look::silver);
        g.fillEllipse (Rectangle<float> (hubR * 2, hubR * 2).withCentre (c));
        g.setColour (Colour (0xff15130f));
        const float a0 = angle * (hubR / juce::jmax (r, hubR));   // full reel turns slower
        for (int i = 0; i < 6; ++i)
        {
            Path tooth;
            tooth.addRectangle (-1.2f, -hubR, 2.4f, hubR * 0.45f);
            g.fillPath (tooth, AffineTransform::rotation (a0 + (float) i * MathConstants<float>::twoPi / 6.0f).translated (c));
        }
        g.fillEllipse (Rectangle<float> (hubR * 0.5f, hubR * 0.5f).withCentre (c));
    }

    if (rec)
    {
        g.setColour (Look::ledRed);
        g.fillEllipse (Rectangle<float> (8.0f, 8.0f).withCentre ({ shell.getRight() - 12.0f, shell.getBottom() - 9.0f }));
    }
}

// ============================================================================
Knob::Knob (AudioProcessorValueTreeState& s, const String& id, const String& label, Colour cap, bool centreDetent)
    : text (label), attachment (s, id, slider)
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    slider.setColour (Slider::thumbColourId, cap);
    slider.setPopupDisplayEnabled (true, true, nullptr);
    if (centreDetent)
        slider.setDoubleClickReturnValue (true, 0.0);
    addAndMakeVisible (slider);
}

void Knob::resized()
{
    auto b = getLocalBounds();
    b.removeFromBottom (14);
    slider.setBounds (b);
}

void Knob::paint (Graphics& g)
{
    g.setColour (Look::silk);
    g.setFont (FontOptions (9.5f, Font::bold));
    g.drawFittedText (text, getLocalBounds().removeFromBottom (14), Justification::centred, 1, 0.7f);
}

Fader::Fader (AudioProcessorValueTreeState& s, const String& id, const String& label)
    : text (label), attachment (s, id, slider)
{
    slider.setSliderStyle (Slider::LinearVertical);
    slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    slider.setDoubleClickReturnValue (true, 0.75);
    addAndMakeVisible (slider);
}

void Fader::resized()
{
    auto b = getLocalBounds();
    b.removeFromBottom (16);
    slider.setBounds (b);
}

void Fader::paint (Graphics& g)
{
    g.setColour (Look::silk);
    g.setFont (FontOptions (10.0f, Font::bold));
    g.drawText (text, getLocalBounds().removeFromBottom (16), Justification::centred);
}
