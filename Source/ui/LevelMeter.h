#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "dsp/AmpEngine.h"

namespace ga
{
/** Waagerechte Pegelanzeige mit Peak-Hold und Clip-LED (Klick auf die LED setzt sie zurueck). */
class LevelMeterComponent : public juce::Component, private juce::Timer
{
public:
    LevelMeterComponent (LevelMeter& m, juce::String labelText) : meter (m), label (std::move (labelText))
    {
        startTimerHz (30);
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (juce::Colours::white.withAlpha (0.8f));
        g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        g.drawText (label, r.removeFromLeft (36.0f), juce::Justification::centredLeft);

        auto led = r.removeFromRight (18.0f).withSizeKeepingCentre (12.0f, 12.0f);
        clipArea = led.toNearestInt();
        g.setColour (meter.clipped.load() ? juce::Colour (0xffff3b30) : juce::Colour (0xff3a2020));
        g.fillEllipse (led);

        auto dbText = r.removeFromRight (64.0f);
        g.setFont (juce::FontOptions (12.0f));
        g.setColour (juce::Colours::white.withAlpha (0.7f));
        g.drawText (level > minDb ? juce::String (level, 1) + " dB" : juce::String ("-inf"), dbText,
                    juce::Justification::centredRight);

        auto bar = r.reduced (4.0f, 6.0f);
        g.setColour (juce::Colour (0xff15171a));
        g.fillRoundedRectangle (bar, 3.0f);

        const auto xFor = [&] (float db) { return bar.getX() + bar.getWidth() * juce::jlimit (0.0f, 1.0f, (db - minDb) / (maxDb - minDb)); };

        // Farbverlauf: gruen bis -12 dB, gelb bis -3 dB, rot darueber
        auto filled = bar.withRight (xFor (level));
        juce::ColourGradient grad (juce::Colour (0xff34c759), bar.getX(), 0, juce::Colour (0xffff3b30), bar.getRight(), 0, false);
        grad.addColour ((double) ((-12.0f - minDb) / (maxDb - minDb)), juce::Colour (0xff34c759));
        grad.addColour ((double) ((-3.0f - minDb) / (maxDb - minDb)), juce::Colour (0xffffcc00));
        g.setGradientFill (grad);
        g.fillRoundedRectangle (filled, 3.0f);

        // Peak-Hold-Strich
        g.setColour (juce::Colours::white);
        g.fillRect (juce::Rectangle<float> (xFor (hold) - 1.0f, bar.getY(), 2.0f, bar.getHeight()));

        // Skala
        g.setColour (juce::Colours::white.withAlpha (0.25f));
        for (float db : { -48.0f, -36.0f, -24.0f, -12.0f, -6.0f, 0.0f })
            g.drawVerticalLine ((int) xFor (db), bar.getY(), bar.getBottom());
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (clipArea.expanded (4).contains (e.getPosition()))
            meter.clipped = false;
    }

private:
    void timerCallback() override
    {
        const float peakDb = juce::Decibels::gainToDecibels (meter.takePeak(), minDb);
        level = juce::jmax (peakDb, level - 1.5f); // ca. 45 dB/s Abfall
        if (peakDb >= hold)
        {
            hold = peakDb;
            holdFrames = 45;
        }
        else if (--holdFrames <= 0)
            hold = juce::jmax (minDb, hold - 1.5f);
        repaint();
    }

    LevelMeter& meter;
    juce::String label;
    static constexpr float minDb = -60.0f, maxDb = 3.0f;
    float level = minDb, hold = minDb;
    int holdFrames = 0;
    juce::Rectangle<int> clipArea;
};
} // namespace ga
