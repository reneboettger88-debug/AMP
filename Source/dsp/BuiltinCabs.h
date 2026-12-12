#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

namespace ga
{
/**
    Eingebaute Boxen: Impulsantworten, die beim Auswaehlen aus einer Filterkette
    erzeugt werden (Resonanz, Mitten, Konus-Spitzen, Abfall nach oben, offene Rueckwand).
    Eigene Abstimmungen, keine Aufnahmen echter Lautsprecher.
*/
namespace BuiltinCabs
{
int getNumCabs() noexcept;
const char* getName (int index) noexcept;
const char* getDescription (int index) noexcept;

/** Erzeugt die Mono-IR der Box bei der angegebenen Samplerate (nicht im Audio-Thread aufrufen). */
juce::AudioBuffer<float> makeImpulseResponse (int index, double sampleRate);
} // namespace BuiltinCabs
} // namespace ga
