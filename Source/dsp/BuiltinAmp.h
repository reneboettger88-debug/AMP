#pragma once

#include <juce_dsp/juce_dsp.h>

#include "Biquad.h"

namespace ga
{
/**
    Klangbeschreibung eines eingebauten Amps.
    Alle Werte sind eigene Abstimmungen, angelehnt an typische Verstaerker-Familien;
    es sind keine Captures echter Geraete.
*/
struct AmpVoicing
{
    const char* name;
    const char* description;
    float tightHz;     // Hochpass am Eingang (wie stramm der Bass in die Verzerrung geht)
    float brightHz;    // Bright-Kondensator: Hoehenanhebung vor der ersten Stufe
    float brightDb;
    float driveDb;     // Verstaerkung in die erste Vorstufe
    int stages;        // Anzahl Roehren-Vorstufen (1 bis 3)
    float stageGainDb; // Verstaerkung zwischen den Vorstufen
    float bias;        // Asymmetrie der Kennlinie (geradzahlige Obertoene)
    float stageLpHz;   // Miller-Tiefpass je Stufe
    float bassDb;      // feste Klangregelung des Amps
    float midHz, midDb, midQ;
    float trebleDb;
    float powerDrive;  // Saettigung der Endstufe
    float outDb;       // Ausgleich auf etwa -18 dB Lautheit
    int defaultCab;    // passende eingebaute Box (Index in BuiltinCabs)
};

/** Eingebautes Amp-Modell: mehrstufige Roehren-Kennlinie mit 4-fach Oversampling. */
class BuiltinAmp
{
public:
    static int getNumVoicings() noexcept;
    static const AmpVoicing& getVoicing (int index) noexcept;

    void prepare (double sampleRate, int maxBlockSize);
    void reset() noexcept;

    /** Darf im Audio-Thread aufgerufen werden (rechnet nur Koeffizienten neu). */
    void setVoicing (int index) noexcept;
    int getVoicingIndex() const noexcept { return current; }

    /** Mono, in-place, Basis-Samplerate. n <= maxBlockSize aus prepare(). */
    void process (float* data, int n) noexcept;

private:
    void updateCoefficients() noexcept;

    juce::dsp::Oversampling<float> oversampler { 1, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false };
    double baseRate = 48000.0, osRate = 192000.0;
    int current = 0;

    Biquad tight, bright, bass, mid, treble, outHp;
    OnePole coupling[3], miller[3];
    double drive = 1.0, stageGain = 1.0, bias = 0.0, biasOffset = 0.0, power = 1.0, powerNorm = 1.0, outGain = 1.0;
    int stages = 1;
};
} // namespace ga
