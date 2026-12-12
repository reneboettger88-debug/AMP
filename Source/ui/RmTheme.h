#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

/**
    René-Modular-Look: Schwarz, Rot, Gold, Frakturschrift.
    Farben aus dem "Rene Distorsion Modular"-Logo abgenommen.
*/
namespace ga::rm
{
inline const juce::Colour black (0xff0a0605);      // Hintergrund
inline const juce::Colour coal (0xff160c0a);       // Flaechen
inline const juce::Colour coalLight (0xff24130f);  // erhabene Flaechen
inline const juce::Colour red (0xffe8321a);        // Leuchtrot
inline const juce::Colour redHot (0xffff5a2a);     // Rot-Orange (Highlights)
inline const juce::Colour redDark (0xff7a160b);    // dunkles Rot (Schatten, Rahmen)
inline const juce::Colour gold (0xffd8bf8a);       // Gold/Beige-Rand
inline const juce::Colour goldDark (0xff8c7448);
inline const juce::Colour text (0xfff1e4cc);       // helle Schrift, leicht warm
inline const juce::Colour quiet (0xffa08a76);      // Nebentext

/** Frakturschrift (UnifrakturMaguntia, SIL OFL), aus den eingebetteten Daten. */
juce::Typeface::Ptr frakturTypeface();
inline juce::FontOptions fraktur (float height) { return juce::FontOptions (frakturTypeface()).withHeight (height); }

/** Das René-Modular-Logo (PNG mit Transparenz). */
juce::Image logoImage();

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    void drawTickBox (juce::Graphics&, juce::Component&, float x, float y, float w, float h, bool ticked, bool enabled,
                      bool over, bool down) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawPopupMenuSectionHeader (juce::Graphics&, const juce::Rectangle<int>&, const juce::String&) override;
};

/** Schmuckrahmen im Stil des Logos: roter Innenrahmen, goldene Kante, abgeschraegte Ecken. */
void drawOrnateFrame (juce::Graphics& g, juce::Rectangle<float> r, float cut = 14.0f);
} // namespace ga::rm
