#include "ui/RmTheme.h"

#include <UiData.h>

namespace ga::rm
{
juce::Typeface::Ptr frakturTypeface()
{
    static juce::Typeface::Ptr tf =
        juce::Typeface::createSystemTypefaceFor (UiData::UnifrakturMaguntia_ttf, (size_t) UiData::UnifrakturMaguntia_ttfSize);
    return tf;
}

juce::Image logoImage()
{
    return juce::ImageCache::getFromMemory (UiData::logo_png, UiData::logo_pngSize);
}

namespace
{
juce::Path cutCornerRect (juce::Rectangle<float> r, float c)
{
    c = juce::jmin (c, r.getWidth() * 0.25f, r.getHeight() * 0.25f);
    juce::Path p;
    p.startNewSubPath (r.getX() + c, r.getY());
    p.lineTo (r.getRight() - c, r.getY());
    p.lineTo (r.getRight(), r.getY() + c);
    p.lineTo (r.getRight(), r.getBottom() - c);
    p.lineTo (r.getRight() - c, r.getBottom());
    p.lineTo (r.getX() + c, r.getBottom());
    p.lineTo (r.getX(), r.getBottom() - c);
    p.lineTo (r.getX(), r.getY() + c);
    p.closeSubPath();
    return p;
}
} // namespace

void drawOrnateFrame (juce::Graphics& g, juce::Rectangle<float> r, float cut)
{
    // dunkle Flaeche mit leichtem Rotschimmer
    auto outer = cutCornerRect (r, cut);
    g.setGradientFill (juce::ColourGradient (coalLight, r.getCentreX(), r.getY(), black, r.getCentreX(), r.getBottom(), false));
    g.fillPath (outer);

    // goldene Aussenkante
    g.setGradientFill (juce::ColourGradient (gold, r.getX(), r.getY(), goldDark, r.getRight(), r.getBottom(), false));
    g.strokePath (outer, juce::PathStrokeType (2.0f));

    // roter Innenrahmen
    auto inner = cutCornerRect (r.reduced (6.0f), juce::jmax (4.0f, cut - 4.0f));
    g.setColour (red.withAlpha (0.9f));
    g.strokePath (inner, juce::PathStrokeType (1.6f));
    g.setColour (redHot.withAlpha (0.18f));
    g.strokePath (inner, juce::PathStrokeType (5.0f));
}

LookAndFeel::LookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, black);
    setColour (juce::Label::textColourId, text);
    setColour (juce::Slider::textBoxTextColourId, gold);
    setColour (juce::Slider::textBoxBackgroundColourId, black.withAlpha (0.6f));
    setColour (juce::Slider::textBoxOutlineColourId, redDark);
    setColour (juce::Slider::textBoxHighlightColourId, red.withAlpha (0.5f));
    setColour (juce::Slider::rotarySliderFillColourId, red);
    setColour (juce::Slider::thumbColourId, gold);
    setColour (juce::TextButton::buttonColourId, coal);
    setColour (juce::TextButton::buttonOnColourId, redDark);
    setColour (juce::TextButton::textColourOffId, text);
    setColour (juce::TextButton::textColourOnId, text);
    setColour (juce::ComboBox::backgroundColourId, coal);
    setColour (juce::ComboBox::textColourId, text);
    setColour (juce::ComboBox::outlineColourId, redDark);
    setColour (juce::ComboBox::arrowColourId, gold);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff120908));
    setColour (juce::PopupMenu::textColourId, text);
    setColour (juce::PopupMenu::headerTextColourId, gold);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, redDark);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::ToggleButton::textColourId, text);
    setColour (juce::ToggleButton::tickColourId, gold);
    setColour (juce::ToggleButton::tickDisabledColourId, quiet);
    setColour (juce::TextEditor::backgroundColourId, black);
    setColour (juce::TextEditor::textColourId, text);
    setColour (juce::TextEditor::outlineColourId, redDark);
    setColour (juce::TextEditor::focusedOutlineColourId, red);
    setColour (juce::CaretComponent::caretColourId, gold);
    setColour (juce::ScrollBar::thumbColourId, redDark);
    setColour (juce::AlertWindow::backgroundColourId, coal);
    setColour (juce::AlertWindow::textColourId, text);
    setColour (juce::ListBox::backgroundColourId, black);
    setColour (juce::ListBox::textColourId, text);
}

void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end,
                                    juce::Slider& s)
{
    auto bounds = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (6.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const float angle = start + pos * (end - start);
    const float track = juce::jmax (3.0f, radius * 0.09f);
    const float arcR = radius - track * 0.5f;

    // Skalenstriche (gold)
    g.setColour (goldDark.withAlpha (0.8f));
    for (int i = 0; i <= 10; ++i)
    {
        const float a = start + (end - start) * (float) i / 10.0f;
        const auto p1 = c.getPointOnCircumference (radius + 1.0f, a);
        const auto p2 = c.getPointOnCircumference (radius + (i % 5 == 0 ? 6.0f : 3.5f), a);
        g.drawLine ({ p1, p2 }, i % 5 == 0 ? 1.6f : 1.0f);
    }

    // Spur und Wertbogen (glimmendes Rot)
    juce::Path bgArc;
    bgArc.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, start, end, true);
    g.setColour (juce::Colour (0xff2a1310));
    g.strokePath (bgArc, juce::PathStrokeType (track, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (s.isEnabled())
    {
        juce::Path valArc;
        valArc.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, start, angle, true);
        g.setColour (redHot.withAlpha (0.25f));
        g.strokePath (valArc, juce::PathStrokeType (track * 2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (red);
        g.strokePath (valArc, juce::PathStrokeType (track, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Knopfkoerper: dunkles Metall mit Goldring
    const float kr = radius * 0.72f;
    auto knob = juce::Rectangle<float> (kr * 2.0f, kr * 2.0f).withCentre (c);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.fillEllipse (knob.translated (0.0f, 3.0f).expanded (1.0f));
    g.setGradientFill (juce::ColourGradient (gold, knob.getX(), knob.getY(), goldDark.darker (0.6f), knob.getRight(),
                                             knob.getBottom(), false));
    g.fillEllipse (knob);
    auto cap = knob.reduced (kr * 0.12f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a2420), cap.getCentreX(), cap.getY(),
                                             juce::Colour (0xff0c0605), cap.getCentreX(), cap.getBottom(), false));
    g.fillEllipse (cap);
    // Riffelung
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    for (int i = 0; i < 24; ++i)
    {
        const float a = juce::MathConstants<float>::twoPi * (float) i / 24.0f;
        g.drawLine ({ c.getPointOnCircumference (cap.getWidth() * 0.5f, a), c.getPointOnCircumference (cap.getWidth() * 0.42f, a) },
                    1.0f);
    }

    // Zeiger
    juce::Path ptr;
    const float pw = juce::jmax (2.5f, kr * 0.12f);
    ptr.addRoundedRectangle (-pw * 0.5f, -cap.getWidth() * 0.5f + 2.0f, pw, cap.getWidth() * 0.42f, pw * 0.5f);
    ptr.applyTransform (juce::AffineTransform::rotation (angle).translated (c.x, c.y));
    g.setColour (redHot);
    g.fillPath (ptr);
}

void LookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    g.setGradientFill (juce::ColourGradient (down ? redDark : coalLight, r.getCentreX(), r.getY(),
                                             down ? redDark.darker() : black, r.getCentreX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (over ? gold : redDark.brighter (0.3f));
    g.drawRoundedRectangle (r, 4.0f, over ? 1.6f : 1.2f);
}

void LookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    auto r = juce::Rectangle<int> (w, h).toFloat().reduced (0.5f);
    g.setGradientFill (juce::ColourGradient (coalLight, 0.0f, 0.0f, black, 0.0f, (float) h, false));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (box.hasKeyboardFocus (true) || box.isMouseOver (true) ? gold : redDark.brighter (0.3f));
    g.drawRoundedRectangle (r, 4.0f, 1.2f);

    auto arrow = juce::Rectangle<float> ((float) w - 22.0f, 0.0f, 14.0f, (float) h).withSizeKeepingCentre (10.0f, 6.0f);
    juce::Path p;
    p.addTriangle (arrow.getX(), arrow.getY(), arrow.getRight(), arrow.getY(), arrow.getCentreX(), arrow.getBottom());
    g.setColour (gold);
    g.fillPath (p);
}

void LookAndFeel::drawTickBox (juce::Graphics& g, juce::Component&, float x, float y, float w, float h, bool ticked,
                               bool enabled, bool over, bool)
{
    auto r = juce::Rectangle<float> (x, y, w, h).reduced (1.0f);
    g.setColour (black);
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (over ? gold : redDark.brighter (0.4f));
    g.drawRoundedRectangle (r, 3.0f, 1.2f);
    if (ticked)
    {
        auto led = r.reduced (r.getWidth() * 0.22f);
        g.setColour ((enabled ? redHot : quiet).withAlpha (0.35f));
        g.fillEllipse (led.expanded (3.0f));
        g.setColour (enabled ? red : quiet);
        g.fillEllipse (led);
    }
}

void LookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                                    juce::Slider::SliderStyle style, juce::Slider& s)
{
    if (style != juce::Slider::LinearHorizontal)
    {
        LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, pos, 0, 0, style, s);
        return;
    }
    auto track = juce::Rectangle<float> ((float) x, (float) y + (float) h * 0.5f - 2.0f, (float) w, 4.0f);
    g.setColour (juce::Colour (0xff2a1310));
    g.fillRoundedRectangle (track, 2.0f);
    g.setColour (red);
    g.fillRoundedRectangle (track.withRight (pos), 2.0f);
    auto thumb = juce::Rectangle<float> (12.0f, 12.0f).withCentre ({ pos, track.getCentreY() });
    g.setColour (gold);
    g.fillEllipse (thumb);
}

void LookAndFeel::drawPopupMenuSectionHeader (juce::Graphics& g, const juce::Rectangle<int>& area, const juce::String& name)
{
    g.setFont (fraktur (19.0f));
    g.setColour (gold);
    g.drawFittedText (name, area.withTrimmedLeft (12).withTrimmedBottom (2), juce::Justification::bottomLeft, 1);
}
} // namespace ga::rm
