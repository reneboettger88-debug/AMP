#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

/**
    Amp-Ansicht: zeichnet zum gewaehlten Amp und zur gewaehlten Box eine Illustration im Stil
    des Vorbilds (Bezug, Frontplatte, Bespannung, Knoepfe). Es sind eigene Zeichnungen ohne
    Hersteller-Logos. Liegt ein eigenes Foto im Bilder-Ordner, wird stattdessen das Foto gezeigt.
*/
namespace ga::art
{
enum class Layout { Head, Combo, TopPanelCombo };
enum class Grill { Plain, Sparkle, Basketweave, Diamond, Mesh, Wheat, Bars };

struct AmpLook
{
    Layout layout;
    float widthCm, heightCm;
    juce::Colour tolex;      // Bezug
    bool tweed;              // Tweed-Stoff statt Kunstleder
    juce::Colour panel;      // Frontplatte
    juce::Colour panelText;
    juce::Colour grill;      // Bespannung
    Grill pattern;
    juce::Colour knob;
    int knobs;
    juce::Colour piping;     // Keder / Zierrand
};

struct CabLook
{
    int speakers;            // 1, 2 oder 4
    float widthCm, heightCm;
    juce::Colour tolex;
    bool tweed;
    juce::Colour grill;
    Grill pattern;
    juce::Colour piping;
};

AmpLook ampLookFor (const juce::String& ampKey);
CabLook cabLookFor (const juce::String& cabKey);

/** Dateiname (ohne Endung) fuer eigene Fotos im Bilder-Ordner, z. B. "us-twin" oder "box-4x12-v30". */
juce::String photoBaseName (const juce::String& key, bool isCab);

class AmpStage : public juce::Component
{
public:
    void setSelection (const juce::String& ampKey, const juce::String& ampName, const juce::String& cabKey,
                       const juce::String& cabName, bool cabOn, const juce::File& ampPhoto, const juce::File& cabPhoto);

    void paint (juce::Graphics&) override;

private:
    juce::String ampKey, ampName, cabKey, cabName;
    bool cabOn = true;
    juce::Image ampPhoto, cabPhoto;
    juce::File ampPhotoFile, cabPhotoFile;
};

void drawAmp (juce::Graphics& g, juce::Rectangle<float> r, const AmpLook& look, const juce::String& plate);
void drawCab (juce::Graphics& g, juce::Rectangle<float> r, const CabLook& look);
} // namespace ga::art
