#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

#include "dsp/AmpEngine.h"

/**
    GitarrenAmp: Mono-Gitarrensignal rein, Amp-Capture + Box-IR, Stereo raus.
    Laeuft als Standalone-App (JUCE-Standalone-Huelle mit Audio-Einstellungen).
*/
class AmpProcessor : public juce::AudioProcessor,
                     private juce::AudioProcessorValueTreeState::Listener,
                     private juce::AsyncUpdater
{
public:
    AmpProcessor();
    ~AmpProcessor() override;

    // --- AudioProcessor ------------------------------------------------------
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "GitarrenAmp"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // --- Amp und Box laden ---------------------------------------------------
    /** Laedt ein .nam im Hintergrund. Ergebnis kommt ueber onStatusChanged. */
    void loadAmpModel (const juce::File& file);
    void loadCabImpulse (const juce::File& file);
    void clearCabImpulse();

    juce::String getAmpName() const;
    juce::String getAmpInfo() const;
    juce::String getCabName() const;
    juce::String getCabInfo() const;
    /** Stabile Schluessel der aktuellen Auswahl (z. B. "us-twin", "dsp:Brit Crunch", "user"). */
    juce::String getAmpKey() const;
    juce::String getCabKey() const;
    juce::File getAmpFile() const;
    juce::File getCabFile() const;
    /** Zeilen "dateiname.png  =  Anzeigename" fuer die Foto-Anleitung im Bilder-Ordner. */
    juce::StringArray getPhotoNameList (bool cabs) const;
    bool isCabEnabled() const noexcept { return pCabOn->load() > 0.5f; }
    juce::String getLastError() const;

    /** Werks-Presets: zuerst die mit echten Captures, danach die synthetischen DSP-Presets. */
    int getNumFactoryPresets() const noexcept;
    juce::String getFactoryPresetName (int index) const;
    /** Index des ersten synthetischen Presets (fuer die Gruppierung in der Auswahl). */
    static int getFirstDspPresetIndex() noexcept;
    /** Setzt Amp, Box und Regler auf ein Werks-Preset (Message-Thread). */
    void applyFactoryPreset (int index);

    /** Wird auf dem Message-Thread aufgerufen, wenn sich Amp, Box oder ein Fehler aendert. */
    std::function<void()> onStatusChanged;

    ga::AmpEngine& getEngine() noexcept { return engine; }
    juce::AudioProcessorValueTreeState& getParameters() noexcept { return params; }
    float getCpuLoad() const { return (float) loadMeasurer.getLoadAsProportion(); }

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

private:
    void installModel (std::unique_ptr<ga::NamModel> m, int choice, juce::File file, juce::String error);
    void loadFactoryAmp (int choice);
    void startModelLoad (int choice, const juce::File& file, const char* data, size_t size, juce::String name);
    void applyParameters() noexcept;
    void updateLatency();
    void setParam (const juce::String& id, float plainValue);

    // Boxwahl: Parameter kann aus jedem Thread kommen, die IR wird auf dem Message-Thread erzeugt.
    void parameterChanged (const juce::String& id, float newValue) override;
    void handleAsyncUpdate() override;

    juce::AudioProcessorValueTreeState params;
    ga::AmpEngine engine;
    juce::AudioProcessLoadMeasurer loadMeasurer;
    juce::ThreadPool loader { 1 };

    // Parameter-Zeiger fuer schnellen Zugriff im Audio-Thread
    std::atomic<float>* pInput = nullptr;
    std::atomic<float>* pGateOn = nullptr;
    std::atomic<float>* pGate = nullptr;
    std::atomic<float>* pBass = nullptr;
    std::atomic<float>* pMiddle = nullptr;
    std::atomic<float>* pTreble = nullptr;
    std::atomic<float>* pPresence = nullptr;
    std::atomic<float>* pMaster = nullptr;
    std::atomic<float>* pCabOn = nullptr;
    std::atomic<float>* pNormalize = nullptr;
    std::atomic<float>* pCalibrate = nullptr;
    std::atomic<float>* pInterfaceDbu = nullptr;
    std::atomic<float>* pInputChannel = nullptr;
    std::atomic<float>* pAmpType = nullptr;
    std::atomic<float>* pCabType = nullptr;
    int loadedCab = -1; // -1 keine, 0 eigene .wav, 1..N eingebaute Box (nur Message-Thread)
    int modelChoice = -1;   // welche ampType-Auswahl das geladene NAM-Modell ist (-1 keins), nur Message-Thread
    int pendingChoice = -1; // gerade ladende Auswahl, nur Message-Thread
    std::atomic<bool> reloadRequested { false };

    mutable juce::CriticalSection statusLock;
    juce::File ampFile, cabFile;
    juce::String ampInfo, lastError;
    std::atomic<double> currentRate { 48000.0 };
    std::atomic<int> currentBlock { 512 };
    std::atomic<int> loadGeneration { 0 };

    JUCE_DECLARE_WEAK_REFERENCEABLE (AmpProcessor)
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AmpProcessor)
};
