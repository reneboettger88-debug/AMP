#pragma once

#include <atomic>
#include <memory>

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>

#include "BuiltinAmp.h"
#include "NamModel.h"

namespace ga
{
/** Pegelmessung fuer die Anzeige: Audio-Thread schreibt, GUI liest. */
struct LevelMeter
{
    std::atomic<float> peak { 0.0f };    // linear, groesster Wert seit dem letzten Abholen
    std::atomic<float> rms { 0.0f };     // linear, letzter Block
    std::atomic<bool> clipped { false }; // >= 0 dBFS seit dem letzten Zuruecksetzen

    void push (const float* data, int n) noexcept
    {
        float p = 0.0f, sum = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            const float a = std::abs (data[i]);
            p = juce::jmax (p, a);
            sum += data[i] * data[i];
        }
        float old = peak.load (std::memory_order_relaxed);
        while (p > old && ! peak.compare_exchange_weak (old, p, std::memory_order_relaxed)) {}
        rms.store (n > 0 ? std::sqrt (sum / (float) n) : 0.0f, std::memory_order_relaxed);
        if (p >= 0.999f)
            clipped.store (true, std::memory_order_relaxed);
    }

    /** Liefert den Spitzenwert seit dem letzten Aufruf und setzt ihn zurueck (GUI-Thread). */
    float takePeak() noexcept { return peak.exchange (0.0f, std::memory_order_relaxed); }
};

/** Noise Gate: erkennt am Eingang, daempft nach dem Amp (damit auch Amp-Rauschen weg ist). */
class NoiseGate
{
public:
    void prepare (double sampleRate) noexcept;
    void setThresholdDb (float db) noexcept { thresholdDb = db; }
    void setEnabled (bool on) noexcept { enabled = on; }

    /** Berechnet aus dem Eingangssignal die Gate-Verstaerkung pro Sample. */
    void computeGains (const float* detector, float* gains, int n) noexcept;

private:
    double sr = 48000.0;
    std::atomic<float> thresholdDb { -70.0f };
    std::atomic<bool> enabled { true };
    float envelope = 0.0f, gain = 1.0f;
    float attackCoeff = 0.0f, releaseCoeff = 0.0f, openStep = 0.0f, closeStep = 0.0f;
    int holdSamples = 0, holdCounter = 0;
    bool open = false;
};

/** Tone-Stack-Nachbildung: Bass, Middle, Treble, Presence als EQ hinter dem Capture. */
class ToneStack
{
public:
    void prepare (double sampleRate) noexcept;
    void setGainsDb (float bass, float middle, float treble, float presence) noexcept;
    void process (float* data, int n) noexcept;

private:
    void update() noexcept;

    using Filter = juce::dsp::IIR::Filter<float>;
    Filter bassF, midF, trebleF, presF;
    double sr = 48000.0;
    float g[4] = { 0, 0, 0, 0 };
    bool dirty = true;
};

/**
    Die komplette Mono-Signalkette:
    Eingangsgain (+Kalibrierung) -> Gate-Erkennung -> NAM-Amp -> Gate -> Tone-Stack -> Box-IR -> Master.

    Parameter-Setter duerfen aus jedem Thread kommen (einfache Floats, pro Block gelesen).
    Modell-Tausch und IR-Laden passieren auf dem Message-Thread.
*/
class AmpEngine
{
public:
    AmpEngine();
    ~AmpEngine();

    void prepare (double sampleRate, int maxBlockSize);
    void process (const float* in, float* out, int numSamples) noexcept;
    void reset() noexcept;

    // --- Parameter ---------------------------------------------------------
    void setInputGainDb (float db) noexcept { inputGainDb = db; }
    void setGate (bool on, float thresholdDb) noexcept { gate.setEnabled (on); gate.setThresholdDb (thresholdDb); }
    void setTone (float bass, float middle, float treble, float presence) noexcept { tone.setGainsDb (bass, middle, treble, presence); }
    void setMasterDb (float db) noexcept { masterDb = db; }
    void setCabEnabled (bool on) noexcept { cabEnabled = on; }
    void setNormalizeOutput (bool on) noexcept { normalize = on; }
    void setCalibration (bool on, float interfaceDbu) noexcept { calibrate = on; interfaceLevelDbu = interfaceDbu; }

    /** 0 = geladenes NAM-Capture, 1..N = eingebauter Amp (BuiltinAmp-Index + 1). */
    void setAmpType (int type) noexcept { ampType = type; }
    int getAmpType() const noexcept { return ampType.load(); }
    /** Ist gerade ein Amp aktiv (eingebaut oder geladenes Capture)? */
    bool hasAmp() const noexcept { return ampType.load() > 0 || modelLoaded.load(); }

    // --- Amp-Modell (Message-Thread) ----------------------------------------
    /** Setzt ein neues Modell ein (muss mit prepare() dieser Engine vorbereitet sein) und gibt das alte zurueck. */
    std::unique_ptr<NamModel> swapModel (std::unique_ptr<NamModel> newModel);
    /** Bereitet ein frisch geladenes Modell auf die aktuelle Samplerate vor. */
    void prepareModel (NamModel& m) const { m.prepare (sampleRate, maxBlock); }
    bool hasModel() const noexcept { return modelLoaded.load(); }
    /** Zusaetzliche Verzoegerung durch das Umrechnen der Samplerate im NAM-Modell (fuer die Latenzmeldung an den Host). */
    int getModelLatencySamples() const noexcept { return modelLatency.load(); }

    // --- Box-IR (Message-Thread) --------------------------------------------
    /** Laedt eine Box-IR (.wav). false, wenn die Datei keine brauchbare IR ist. */
    bool loadImpulseResponse (const juce::File& wav);
    bool loadImpulseResponse (const void* wavData, size_t size);
    bool loadImpulseResponse (std::unique_ptr<juce::InputStream> stream);
    /** Laedt eine erzeugte IR (eingebaute DSP-Box). */
    void loadImpulseResponse (juce::AudioBuffer<float>&& ir, double irSampleRate);
    void clearImpulseResponse();
    bool hasImpulseResponse() const noexcept { return irLoaded.load(); }

    double getSampleRate() const noexcept { return sampleRate; }
    int getMaxBlockSize() const noexcept { return maxBlock; }
    /** Effektive Eingangsverstaerkung in dB (Regler + Kalibrierung) fuer die Anzeige. */
    float getEffectiveInputGainDb() const noexcept;
    float getOutputTrimDb() const noexcept;

    LevelMeter inputMeter, outputMeter;

private:
    void processChunk (const float* in, float* out, int n) noexcept;

    double sampleRate = 48000.0;
    int maxBlock = 512;

    std::atomic<float> inputGainDb { 0.0f }, masterDb { 0.0f }, interfaceLevelDbu { 12.0f };
    std::atomic<bool> cabEnabled { true }, normalize { true }, calibrate { false };

    juce::SpinLock modelLock;
    std::unique_ptr<NamModel> model;
    std::atomic<bool> modelLoaded { false };
    std::atomic<int> modelLatency { 0 };
    std::atomic<float> modelInputDbu { 0.0f }, modelLoudnessDb { 0.0f };
    std::atomic<bool> modelHasInputLevel { false }, modelHasLoudness { false };

    std::atomic<int> ampType { 0 };
    BuiltinAmp builtin;

    NoiseGate gate;
    ToneStack tone;
    juce::dsp::Convolution cab;
    std::atomic<bool> irLoaded { false };
    // juce::dsp::Convolution reicht neue IRs aus loadImpulseResponse() UND aus process() in dieselbe
    // Warteschlange ein, die nur einen Schreiber vertraegt. Laeuft Audio waehrend eines IR-Wechsels,
    // kann das die Warteschlange beschaedigen (Absturz "bad_function_call", gefunden mit pluginval).
    // Der Lock wird nur fuer das Einreihen gehalten (keine Allokation, wenige Mikrosekunden).
    juce::SpinLock cabLock;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> inGain, outGain;
    std::vector<float> work, gateGains;
};
} // namespace ga
