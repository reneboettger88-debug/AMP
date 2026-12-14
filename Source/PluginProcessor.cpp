#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "FactoryPresets.h"
#include "dsp/BuiltinCabs.h"
#include "presets/FactoryContent.h"
#include "ui/AmpArt.h"

namespace ids
{
static const juce::String input = "input", gateOn = "gateOn", gate = "gate", bass = "bass", middle = "middle",
                          treble = "treble", presence = "presence", master = "master", cabOn = "cabOn",
                          normalize = "normalize", calibrate = "calibrate", interfaceDbu = "interfaceDbu",
                          inputChannel = "inputChannel", ampType = "ampType", cabType = "cabType";
}

namespace
{
/*  Belegung der Auswahl-Parameter
    ampType: 0 = eigenes Capture, 1..A = mitgelieferte NAM-Captures, danach die synthetischen DSP-Amps
    cabType: 0 = eigene IR,       1..C = mitgelieferte IRs,          danach die berechneten DSP-Boxen   */
constexpr int numNamAmps = ga::factory::numAmps;
constexpr int numIrCabs = ga::factory::numCabs;

bool isNamChoice (int choice) noexcept { return choice >= 1 && choice <= numNamAmps; }
int dspAmpIndex (int choice) noexcept { return choice > numNamAmps ? choice - numNamAmps - 1 : -1; }
bool isIrChoice (int choice) noexcept { return choice >= 1 && choice <= numIrCabs; }
int dspCabIndex (int choice) noexcept { return choice > numIrCabs ? choice - numIrCabs - 1 : -1; }

juce::StringArray ampTypeNames()
{
    juce::StringArray s { "Eigenes Capture (.nam)" };
    for (auto& a : ga::factory::amps)
        s.add (a.name);
    for (int i = 0; i < ga::BuiltinAmp::getNumVoicings(); ++i)
        s.add (juce::String (ga::BuiltinAmp::getVoicing (i).name) + " (DSP)");
    return s;
}

juce::StringArray cabTypeNames()
{
    juce::StringArray s { "Eigene IR (.wav)" };
    for (auto& c : ga::factory::cabs)
        s.add (c.name);
    for (int i = 0; i < ga::BuiltinCabs::getNumCabs(); ++i)
        s.add (juce::String (ga::BuiltinCabs::getName (i)) + " (DSP)");
    return s;
}

// Stabile Schluessel fuer den gespeicherten Zustand (Indizes koennen sich mit neuen Amps verschieben)
juce::String ampChoiceKey (int choice)
{
    if (isNamChoice (choice))
        return ga::factory::amps[choice - 1].id;
    if (const int d = dspAmpIndex (choice); d >= 0 && d < ga::BuiltinAmp::getNumVoicings())
        return "dsp:" + juce::String (ga::BuiltinAmp::getVoicing (d).name);
    return "user";
}

int ampChoiceFromKey (const juce::String& key)
{
    for (int i = 0; i < numNamAmps; ++i)
        if (key == ga::factory::amps[i].id)
            return i + 1;
    for (int i = 0; i < ga::BuiltinAmp::getNumVoicings(); ++i)
        if (key == "dsp:" + juce::String (ga::BuiltinAmp::getVoicing (i).name))
            return numNamAmps + 1 + i;
    return key == "user" ? 0 : -1;
}

juce::String cabChoiceKey (int choice)
{
    if (isIrChoice (choice))
        return ga::factory::cabs[choice - 1].id;
    if (const int d = dspCabIndex (choice); d >= 0 && d < ga::BuiltinCabs::getNumCabs())
        return "dsp:" + juce::String (ga::BuiltinCabs::getName (d));
    return "user";
}

int cabChoiceFromKey (const juce::String& key)
{
    for (int i = 0; i < numIrCabs; ++i)
        if (key == ga::factory::cabs[i].id)
            return i + 1;
    for (int i = 0; i < ga::BuiltinCabs::getNumCabs(); ++i)
        if (key == "dsp:" + juce::String (ga::BuiltinCabs::getName (i)))
            return numIrCabs + 1 + i;
    return key == "user" ? 0 : -1;
}

int ampChoiceForId (const char* id)
{
    for (int i = 0; i < numNamAmps; ++i)
        if (juce::String (id) == ga::factory::amps[i].id)
            return i + 1;
    return 1;
}

constexpr double builtinIrRate = 48000.0; // die Faltung rechnet bei Bedarf auf die Geraeterate um
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout AmpProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;

    auto db = [] (const String& id, const String& name, float lo, float hi, float def)
    {
        return std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (lo, hi, 0.1f), def,
                                                      AudioParameterFloatAttributes().withLabel ("dB"));
    };

    l.add (db (ids::input, "Gain (Eingang)", -24.0f, 24.0f, 0.0f));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { ids::gateOn, 1 }, "Gate an", true));
    l.add (db (ids::gate, "Gate-Schwelle", -100.0f, -20.0f, -70.0f));
    l.add (db (ids::bass, "Bass", -12.0f, 12.0f, 0.0f));
    l.add (db (ids::middle, "Middle", -12.0f, 12.0f, 0.0f));
    l.add (db (ids::treble, "Treble", -12.0f, 12.0f, 0.0f));
    l.add (db (ids::presence, "Presence", -12.0f, 12.0f, 0.0f));
    l.add (db (ids::master, "Master", -40.0f, 24.0f, 0.0f));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { ids::cabOn, 1 }, "Box an", true));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { ids::normalize, 1 }, "Lautheit angleichen", true));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { ids::calibrate, 1 }, "Eingang kalibrieren", false));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { ids::interfaceDbu, 1 }, "Interface-Pegel bei 0 dBFS",
                                                  NormalisableRange<float> (-10.0f, 30.0f, 0.1f), 12.0f,
                                                  AudioParameterFloatAttributes().withLabel ("dBu")));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::inputChannel, 1 }, "Eingangskanal",
                                                   StringArray { "Links", "Rechts", "Summe L+R" }, 0));
    // Standard beim ersten Start: erstes Werks-Preset (wird im Konstruktor gesetzt)
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::ampType, 2 }, "Amp", ampTypeNames(), 1));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::cabType, 2 }, "Box", cabTypeNames(), 1));
    return l;
}

AmpProcessor::AmpProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Eingang", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Ausgang", juce::AudioChannelSet::stereo(), true)),
      params (*this, nullptr, "GitarrenAmp", createLayout())
{
    pInput = params.getRawParameterValue (ids::input);
    pGateOn = params.getRawParameterValue (ids::gateOn);
    pGate = params.getRawParameterValue (ids::gate);
    pBass = params.getRawParameterValue (ids::bass);
    pMiddle = params.getRawParameterValue (ids::middle);
    pTreble = params.getRawParameterValue (ids::treble);
    pPresence = params.getRawParameterValue (ids::presence);
    pMaster = params.getRawParameterValue (ids::master);
    pCabOn = params.getRawParameterValue (ids::cabOn);
    pNormalize = params.getRawParameterValue (ids::normalize);
    pCalibrate = params.getRawParameterValue (ids::calibrate);
    pInterfaceDbu = params.getRawParameterValue (ids::interfaceDbu);
    pInputChannel = params.getRawParameterValue (ids::inputChannel);
    pAmpType = params.getRawParameterValue (ids::ampType);
    pCabType = params.getRawParameterValue (ids::cabType);

    applyParameters();
    engine.prepare (48000.0, 512);

    params.addParameterListener (ids::cabType, this);
    params.addParameterListener (ids::ampType, this);
    applyFactoryPreset (0); // Standardklang beim ersten Start; ein gespeicherter Zustand ersetzt ihn
    handleAsyncUpdate();
}

AmpProcessor::~AmpProcessor()
{
    params.removeParameterListener (ids::cabType, this);
    params.removeParameterListener (ids::ampType, this);
    cancelPendingUpdate();
    loader.removeAllJobs (true, 5000);
}

void AmpProcessor::setParam (const juce::String& id, float plainValue)
{
    if (auto* p = params.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (plainValue));
}

void AmpProcessor::parameterChanged (const juce::String& id, float)
{
    if (id == ids::cabType || id == ids::ampType)
        triggerAsyncUpdate();
}

void AmpProcessor::handleAsyncUpdate()
{
    if (reloadRequested.exchange (false))
    {
        // nach dem Wiederherstellen eines Zustands: Box und ggf. eigenes Capture neu laden
        loadedCab = -1;
        if ((int) pAmpType->load() == 0)
            modelChoice = -2;
    }

    // --- Amp: NAM-Capture laden, falls die Auswahl ein anderes verlangt -------
    const int wantedAmp = (int) pAmpType->load();
    if (wantedAmp == 0)
    {
        juce::File file;
        {
            const juce::ScopedLock sl (statusLock);
            file = ampFile;
        }
        if (modelChoice != 0 && pendingChoice != 0)
        {
            if (file.existsAsFile())
                loadAmpModel (file);
            else if (modelChoice != -1)
            {
                // kein eigenes Capture vorhanden: nicht still das mitgelieferte weiterspielen
                ++loadGeneration;
                pendingChoice = -1;
                auto old = engine.swapModel (nullptr);
                old.reset();
                modelChoice = -1;
            }
        }
    }
    else if (isNamChoice (wantedAmp) && modelChoice != wantedAmp && pendingChoice != wantedAmp)
    {
        loadFactoryAmp (wantedAmp);
    }

    // --- Box ------------------------------------------------------------------
    const int wanted = (int) pCabType->load();
    if (wanted != loadedCab)
    {
        if (isIrChoice (wanted))
        {
            int size = 0;
            const auto& c = ga::factory::cabs[wanted - 1];
            const char* data = ga::factory::getResource (c.resource, size);
            if (data == nullptr || ! engine.loadImpulseResponse (data, (size_t) size))
            {
                const juce::ScopedLock sl (statusLock);
                lastError = juce::String ("Mitgelieferte Box fehlt: ") + c.name;
            }
            loadedCab = wanted;
        }
        else if (const int d = dspCabIndex (wanted); d >= 0)
        {
            engine.loadImpulseResponse (ga::BuiltinCabs::makeImpulseResponse (d, builtinIrRate), builtinIrRate);
            loadedCab = wanted;
        }
        else
        {
            // "Eigene IR": die zuletzt geladene .wav wieder einsetzen, falls vorhanden
            juce::File file;
            {
                const juce::ScopedLock sl (statusLock);
                file = cabFile;
            }
            if (! file.existsAsFile() || ! engine.loadImpulseResponse (file))
                engine.clearImpulseResponse();
            loadedCab = 0;
        }
    }

    updateLatency();
    if (onStatusChanged)
        onStatusChanged();
}

int AmpProcessor::getNumFactoryPresets() const noexcept
{
    return ga::factory::numPresets + ga::numFactoryPresets;
}

int AmpProcessor::getFirstDspPresetIndex() noexcept
{
    return ga::factory::numPresets;
}

juce::String AmpProcessor::getFactoryPresetName (int index) const
{
    if (index >= 0 && index < ga::factory::numPresets)
        return ga::factory::presets[index].name;
    index -= ga::factory::numPresets;
    if (index >= 0 && index < ga::numFactoryPresets)
        return ga::factoryPresets[index].name;
    return {};
}

void AmpProcessor::applyFactoryPreset (int index)
{
    if (index < 0 || index >= getNumFactoryPresets())
        return;

    if (index < ga::factory::numPresets)
    {
        // Preset mit echtem Amp-Capture und Box-IR
        const auto& p = ga::factory::presets[index];
        setParam (ids::ampType, (float) ampChoiceForId (p.amp));
        const auto* cab = ga::factory::findCab (p.cab);
        if (cab != nullptr)
            setParam (ids::cabType, (float) (1 + (int) (cab - ga::factory::cabs)));
        setParam (ids::cabOn, cab != nullptr ? 1.0f : 0.0f); // ohne Box: das Capture enthaelt die Box schon
        setParam (ids::input, p.gain);
        setParam (ids::gateOn, 1.0f);
        setParam (ids::gate, p.gate);
        setParam (ids::bass, p.bass);
        setParam (ids::middle, p.middle);
        setParam (ids::treble, p.treble);
        setParam (ids::presence, p.presence);
        setParam (ids::master, p.master);
    }
    else
    {
        // synthetisches Preset (eingebauter DSP-Amp und berechnete Box)
        const auto& p = ga::factoryPresets[index - ga::factory::numPresets];
        setParam (ids::ampType, (float) (numNamAmps + 1 + p.amp));
        setParam (ids::cabType, (float) (numIrCabs + 1 + p.cab));
        setParam (ids::cabOn, 1.0f);
        setParam (ids::input, p.gain);
        setParam (ids::gateOn, p.gateOn ? 1.0f : 0.0f);
        setParam (ids::gate, p.gateDb);
        setParam (ids::bass, p.bass);
        setParam (ids::middle, p.middle);
        setParam (ids::treble, p.treble);
        setParam (ids::presence, p.presence);
        setParam (ids::master, p.master);
    }
    if (onStatusChanged)
        onStatusChanged();
}

bool AmpProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    const auto ok = [] (const juce::AudioChannelSet& s)
    { return s == juce::AudioChannelSet::mono() || s == juce::AudioChannelSet::stereo(); };
    return ok (in) && ok (out);
}

void AmpProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentRate = sampleRate;
    currentBlock = samplesPerBlock;
    loadMeasurer.reset (sampleRate, samplesPerBlock);
    applyParameters();
    engine.prepare (sampleRate, samplesPerBlock);
    updateLatency();
}

void AmpProcessor::updateLatency()
{
    // Nur NAM-Captures mit anderer Samplerate als der Host verzoegern (Resampler); DSP-Amps nicht.
    const bool usesModel = dspAmpIndex ((int) pAmpType->load()) < 0;
    const int latency = usesModel ? engine.getModelLatencySamples() : 0;
    if (latency != getLatencySamples())
        setLatencySamples (latency);
}

void AmpProcessor::applyParameters() noexcept
{
    engine.setInputGainDb (pInput->load());
    engine.setGate (pGateOn->load() > 0.5f, pGate->load());
    engine.setTone (pBass->load(), pMiddle->load(), pTreble->load(), pPresence->load());
    engine.setMasterDb (pMaster->load());
    engine.setCabEnabled (pCabOn->load() > 0.5f);
    engine.setNormalizeOutput (pNormalize->load() > 0.5f);
    engine.setCalibration (pCalibrate->load() > 0.5f, pInterfaceDbu->load());
    // NAM-Captures (eigene und mitgelieferte) laufen ueber das geladene Modell, DSP-Amps ueber BuiltinAmp
    engine.setAmpType (dspAmpIndex ((int) pAmpType->load()) + 1);
}

void AmpProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const juce::AudioProcessLoadMeasurer::ScopedTimer timer (loadMeasurer, buffer.getNumSamples());

    applyParameters();

    const int n = buffer.getNumSamples();
    const int numIn = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    if (n == 0 || numOut == 0)
        return;

    // Mono-Eingang aus dem gewaehlten Kanal bilden (Kanal 0 dient als Arbeitspuffer).
    float* mono = buffer.getWritePointer (0);
    const int choice = (int) pInputChannel->load();
    if (numIn >= 2)
    {
        if (choice == 1)
            juce::FloatVectorOperations::copy (mono, buffer.getReadPointer (1), n);
        else if (choice == 2)
        {
            juce::FloatVectorOperations::add (mono, buffer.getReadPointer (1), n);
            juce::FloatVectorOperations::multiply (mono, 0.5f, n);
        }
    }
    else if (numIn == 0)
        juce::FloatVectorOperations::clear (mono, n);

    engine.process (mono, mono, n);

    for (int ch = 1; ch < numOut; ++ch)
        buffer.copyFrom (ch, 0, mono, n);
}

// ============================================================================
// Amp und Box
// ============================================================================
void AmpProcessor::loadAmpModel (const juce::File& file)
{
    startModelLoad (0, file, nullptr, 0, {});
}

void AmpProcessor::loadFactoryAmp (int choice)
{
    const auto& a = ga::factory::amps[choice - 1];
    int size = 0;
    const char* data = ga::factory::getResource (a.resource, size);
    if (data == nullptr)
    {
        const juce::ScopedLock sl (statusLock);
        lastError = juce::String ("Mitgelieferter Amp fehlt: ") + a.name;
        return;
    }
    startModelLoad (choice, {}, data, (size_t) size, a.name);
}

void AmpProcessor::startModelLoad (int choice, const juce::File& file, const char* data, size_t size, juce::String name)
{
    const int gen = ++loadGeneration;
    pendingChoice = choice;
    const double rate = currentRate.load();
    const int block = currentBlock.load();
    juce::WeakReference<AmpProcessor> weak (this);

    loader.addJob ([weak, choice, file, data, size, name, gen, rate, block]
    {
        std::string error;
        auto model = data != nullptr ? ga::NamModel::loadFromMemory (data, size, name.toStdString(), error)
                                     : ga::NamModel::load (file.getFullPathName().toStdString(), error);
        if (model != nullptr)
        {
            try { model->prepare (rate, block); }
            catch (const std::exception& e) { error = e.what(); model.reset(); }
        }

        auto shared = std::make_shared<std::unique_ptr<ga::NamModel>> (std::move (model));
        juce::MessageManager::callAsync ([weak, shared, choice, file, gen, error]
        {
            if (auto* self = weak.get())
                if (gen == self->loadGeneration.load())
                    self->installModel (std::move (*shared), choice, file, juce::String (error));
        });
    });
}

void AmpProcessor::installModel (std::unique_ptr<ga::NamModel> m, int choice, juce::File file, juce::String error)
{
    pendingChoice = -1;
    if (m == nullptr)
    {
        const juce::ScopedLock sl (statusLock);
        lastError = "Amp konnte nicht geladen werden: " + error;
    }
    else
    {
        // Samplerate oder Blockgroesse koennen sich waehrend des Ladens geaendert haben.
        engine.prepareModel (*m);

        juce::String info;
        info << juce::String (m->getModelSampleRate() / 1000.0, 1) << " kHz";
        if (m->isResampling())
            info << " (umgerechnet)";
        info << (m->hasInputLevel() ? ", kalibrierbar (" + juce::String (m->getInputLevelDbu(), 1) + " dBu)" : ", ohne Kalibrierwert");

        auto old = engine.swapModel (std::move (m));
        old.reset(); // altes Modell hier freigeben, nicht im Audio-Thread
        modelChoice = choice;

        {
            const juce::ScopedLock sl (statusLock);
            if (choice == 0)
                ampFile = file;
            ampInfo = info;
            lastError.clear();
        }
        if (choice == 0)
            setParam (ids::ampType, 0.0f); // geladenes eigenes Capture ist jetzt der aktive Amp
        updateLatency();
    }

    if (onStatusChanged)
        onStatusChanged();
}

void AmpProcessor::loadCabImpulse (const juce::File& file)
{
    if (! file.existsAsFile())
    {
        const juce::ScopedLock sl (statusLock);
        lastError = "Box-IR nicht gefunden: " + file.getFullPathName();
    }
    else if (! engine.loadImpulseResponse (file))
    {
        const juce::ScopedLock sl (statusLock);
        lastError = "Keine gueltige Box-IR (.wav): " + file.getFileName();
    }
    else
    {
        {
            const juce::ScopedLock sl (statusLock);
            cabFile = file;
            lastError.clear();
        }
        loadedCab = 0;
        setParam (ids::cabType, 0.0f); // eigene IR ist jetzt die aktive Box
    }
    if (onStatusChanged)
        onStatusChanged();
}

void AmpProcessor::clearCabImpulse()
{
    engine.clearImpulseResponse();
    {
        const juce::ScopedLock sl (statusLock);
        cabFile = juce::File();
    }
    loadedCab = -1;
    setParam (ids::cabType, 0.0f);
    if (onStatusChanged)
        onStatusChanged();
}

juce::String AmpProcessor::getAmpName() const
{
    const int t = (int) pAmpType->load();
    if (isNamChoice (t))
        return ga::factory::amps[t - 1].name;
    if (const int d = dspAmpIndex (t); d >= 0)
        return ga::BuiltinAmp::getVoicing (d).name;
    const juce::ScopedLock sl (statusLock);
    return ampFile == juce::File() ? juce::String ("Kein Capture geladen") : ampFile.getFileNameWithoutExtension();
}

juce::String AmpProcessor::getAmpInfo() const
{
    const int t = (int) pAmpType->load();
    if (isNamChoice (t))
    {
        const auto& a = ga::factory::amps[t - 1];
        return juce::String (a.style) + " - " + a.credit;
    }
    if (const int d = dspAmpIndex (t); d >= 0)
        return juce::String (ga::BuiltinAmp::getVoicing (d).description) + " (synthetisch, kein Capture)";
    const juce::ScopedLock sl (statusLock);
    if (ampFile == juce::File())
        return "Kein Capture geladen: \"Amp laden ...\" oder .nam hierher ziehen";
    return ampFile.getFileNameWithoutExtension() + " - " + ampInfo;
}

juce::String AmpProcessor::getCabName() const
{
    const int t = (int) pCabType->load();
    if (isIrChoice (t))
        return ga::factory::cabs[t - 1].name;
    if (const int d = dspCabIndex (t); d >= 0)
        return ga::BuiltinCabs::getName (d);
    const juce::ScopedLock sl (statusLock);
    return cabFile == juce::File() ? juce::String ("Keine Box geladen") : cabFile.getFileNameWithoutExtension();
}

juce::String AmpProcessor::getCabInfo() const
{
    juce::String off = pCabOn->load() > 0.5f ? juce::String() : juce::String (" [Box aus]");
    const int t = (int) pCabType->load();
    if (isIrChoice (t))
        return juce::String ("IR: ") + ga::factory::cabs[t - 1].credit + off;
    if (const int d = dspCabIndex (t); d >= 0)
        return juce::String (ga::BuiltinCabs::getDescription (d)) + " (berechnet)" + off;
    const juce::ScopedLock sl (statusLock);
    return (cabFile == juce::File() ? juce::String ("Keine IR geladen: \"Box laden ...\" oder .wav hierher ziehen")
                                    : cabFile.getFileNameWithoutExtension()) + off;
}

juce::String AmpProcessor::getAmpKey() const { return ampChoiceKey ((int) pAmpType->load()); }
juce::String AmpProcessor::getCabKey() const { return cabChoiceKey ((int) pCabType->load()); }

juce::StringArray AmpProcessor::getPhotoNameList (bool cabs) const
{
    juce::StringArray lines;
    auto* p = dynamic_cast<juce::AudioParameterChoice*> (params.getParameter (cabs ? ids::cabType : ids::ampType));
    if (p == nullptr)
        return lines;
    for (int i = 1; i < p->choices.size(); ++i)
    {
        const auto key = cabs ? cabChoiceKey (i) : ampChoiceKey (i);
        lines.add ((ga::art::photoBaseName (key, cabs) + ".png").paddedRight (' ', 34) + "= " + p->choices[i]);
    }
    return lines;
}

juce::File AmpProcessor::getAmpFile() const
{
    const juce::ScopedLock sl (statusLock);
    return ampFile;
}

juce::File AmpProcessor::getCabFile() const
{
    const juce::ScopedLock sl (statusLock);
    return cabFile;
}

juce::String AmpProcessor::getLastError() const
{
    const juce::ScopedLock sl (statusLock);
    return lastError;
}

// ============================================================================
// Zustand speichern (die Standalone-Huelle sichert ihn beim Beenden)
// ============================================================================
void AmpProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = params.copyState();
    {
        const juce::ScopedLock sl (statusLock);
        state.setProperty ("ampPath", ampFile.getFullPathName(), nullptr);
        state.setProperty ("cabPath", cabFile.getFullPathName(), nullptr);
    }
    state.setProperty ("ampKey", ampChoiceKey ((int) pAmpType->load()), nullptr);
    state.setProperty ("cabKey", cabChoiceKey ((int) pCabType->load()), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void AmpProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (params.state.getType()))
        return;

    auto state = juce::ValueTree::fromXml (*xml);
    params.replaceState (state);

    const auto fileFrom = [&state] (const char* key)
    {
        const auto path = state.getProperty (key).toString();
        return juce::File::isAbsolutePath (path) ? juce::File (path) : juce::File();
    };
    const auto amp = fileFrom ("ampPath");
    const auto cab = fileFrom ("cabPath");

    // Amp/Box ueber stabile Schluessel wiederherstellen. Aeltere Zustaende ohne Schluessel:
    // war eine Datei geladen, ist sie aktiv, sonst bleibt das Standard-Preset.
    const int ampChoice = ampChoiceFromKey (state.getProperty ("ampKey").toString());
    const int cabChoice = cabChoiceFromKey (state.getProperty ("cabKey").toString());
    if (ampChoice >= 0)
        setParam (ids::ampType, (float) ampChoice);
    else if (amp.existsAsFile())
        setParam (ids::ampType, 0.0f);
    else
        applyFactoryPreset (0);
    if (cabChoice >= 0)
        setParam (ids::cabType, (float) cabChoice);
    else if (cab.existsAsFile())
        setParam (ids::cabType, 0.0f);

    {
        const juce::ScopedLock sl (statusLock);
        ampFile = amp.existsAsFile() ? amp : juce::File();
        cabFile = cab.existsAsFile() ? cab : juce::File();
    }
    // Laden nur auf dem Message-Thread: Hosts (und pluginval) rufen setStateInformation auch aus
    // Hintergrund-Threads auf, die Faltung darf aber nur von einem Thread aus neue IRs bekommen.
    reloadRequested = true;
    if (juce::MessageManager::existsAndIsCurrentThread())
        handleAsyncUpdate();
    else
        triggerAsyncUpdate();
}

juce::AudioProcessorEditor* AmpProcessor::createEditor()
{
    return new AmpEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AmpProcessor();
}
