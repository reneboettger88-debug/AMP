#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "FactoryPresets.h"
#include "dsp/BuiltinCabs.h"

namespace ids
{
static const juce::String input = "input", gateOn = "gateOn", gate = "gate", bass = "bass", middle = "middle",
                          treble = "treble", presence = "presence", master = "master", cabOn = "cabOn",
                          normalize = "normalize", calibrate = "calibrate", interfaceDbu = "interfaceDbu",
                          inputChannel = "inputChannel", ampType = "ampType", cabType = "cabType";
}

namespace
{
juce::StringArray ampTypeNames()
{
    juce::StringArray s { "Eigenes Capture (.nam)" };
    for (int i = 0; i < ga::BuiltinAmp::getNumVoicings(); ++i)
        s.add (ga::BuiltinAmp::getVoicing (i).name);
    return s;
}

juce::StringArray cabTypeNames()
{
    juce::StringArray s { "Eigene IR (.wav)" };
    for (int i = 0; i < ga::BuiltinCabs::getNumCabs(); ++i)
        s.add (ga::BuiltinCabs::getName (i));
    return s;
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
    l.add (db (ids::master, "Master", -40.0f, 12.0f, 0.0f));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { ids::cabOn, 1 }, "Box an", true));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { ids::normalize, 1 }, "Lautheit angleichen", true));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { ids::calibrate, 1 }, "Eingang kalibrieren", false));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { ids::interfaceDbu, 1 }, "Interface-Pegel bei 0 dBFS",
                                                  NormalisableRange<float> (-10.0f, 30.0f, 0.1f), 12.0f,
                                                  AudioParameterFloatAttributes().withLabel ("dBu")));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::inputChannel, 1 }, "Eingangskanal",
                                                   StringArray { "Links", "Rechts", "Summe L+R" }, 0));
    // Standard beim ersten Start: Werks-Preset "Clean Glas" (US Clean + 1x12 Open Back)
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::ampType, 1 }, "Amp", ampTypeNames(), 1));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::cabType, 1 }, "Box", cabTypeNames(), 1));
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
    handleAsyncUpdate(); // Standard-Box sofort laden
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
    // "Eigenes Capture" gewaehlt, aber noch keins im Speicher: das zuletzt benutzte nachladen
    if ((int) pAmpType->load() == 0 && ! engine.hasModel() && ! ampLoadPending)
    {
        juce::File file;
        {
            const juce::ScopedLock sl (statusLock);
            file = ampFile;
        }
        if (file.existsAsFile())
            loadAmpModel (file);
    }

    const int wanted = (int) pCabType->load();
    if (wanted == loadedCab)
    {
        if (onStatusChanged)
            onStatusChanged();
        return;
    }

    if (wanted > 0)
    {
        engine.loadImpulseResponse (ga::BuiltinCabs::makeImpulseResponse (wanted - 1, builtinIrRate), builtinIrRate);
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
        if (file.existsAsFile())
            engine.loadImpulseResponse (file);
        else
            engine.clearImpulseResponse();
        loadedCab = 0;
    }

    if (onStatusChanged)
        onStatusChanged();
}

void AmpProcessor::applyFactoryPreset (int index)
{
    if (index < 0 || index >= ga::numFactoryPresets)
        return;
    const auto& p = ga::factoryPresets[index];
    setParam (ids::ampType, (float) (p.amp + 1));
    setParam (ids::cabType, (float) (p.cab + 1));
    setParam (ids::cabOn, 1.0f);
    setParam (ids::input, p.gain);
    setParam (ids::gateOn, p.gateOn ? 1.0f : 0.0f);
    setParam (ids::gate, p.gateDb);
    setParam (ids::bass, p.bass);
    setParam (ids::middle, p.middle);
    setParam (ids::treble, p.treble);
    setParam (ids::presence, p.presence);
    setParam (ids::master, p.master);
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
    engine.setAmpType ((int) pAmpType->load());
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
    const int gen = ++loadGeneration;
    ampLoadPending = true;
    const double rate = currentRate.load();
    const int block = currentBlock.load();
    juce::WeakReference<AmpProcessor> weak (this);

    loader.addJob ([weak, file, gen, rate, block]
    {
        std::string error;
        auto model = ga::NamModel::load (file.getFullPathName().toStdString(), error);
        if (model != nullptr)
        {
            try { model->prepare (rate, block); }
            catch (const std::exception& e) { error = e.what(); model.reset(); }
        }

        auto shared = std::make_shared<std::unique_ptr<ga::NamModel>> (std::move (model));
        juce::MessageManager::callAsync ([weak, shared, file, gen, error]
        {
            if (auto* self = weak.get())
                if (gen == self->loadGeneration.load())
                    self->installModel (std::move (*shared), file, juce::String (error));
        });
    });
}

void AmpProcessor::installModel (std::unique_ptr<ga::NamModel> m, juce::File file, juce::String error)
{
    ampLoadPending = false;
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

        {
            const juce::ScopedLock sl (statusLock);
            ampFile = file;
            ampInfo = info;
            lastError.clear();
        }
        setParam (ids::ampType, 0.0f); // geladenes Capture ist jetzt der aktive Amp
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
    else
    {
        engine.loadImpulseResponse (file);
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
    if (const int t = (int) pAmpType->load(); t > 0)
        return ga::BuiltinAmp::getVoicing (t - 1).name;
    const juce::ScopedLock sl (statusLock);
    return ampFile == juce::File() ? juce::String ("Kein Capture geladen") : ampFile.getFileNameWithoutExtension();
}

juce::String AmpProcessor::getAmpInfo() const
{
    if (const int t = (int) pAmpType->load(); t > 0)
        return juce::String (ga::BuiltinAmp::getVoicing (t - 1).description) + " (eingebaut)";
    const juce::ScopedLock sl (statusLock);
    if (ampFile == juce::File())
        return "Kein Capture geladen: \"Amp laden ...\" oder .nam hierher ziehen";
    return ampFile.getFileNameWithoutExtension() + " - " + ampInfo;
}

juce::String AmpProcessor::getCabName() const
{
    if (const int t = (int) pCabType->load(); t > 0)
        return ga::BuiltinCabs::getName (t - 1);
    const juce::ScopedLock sl (statusLock);
    return cabFile == juce::File() ? juce::String ("Keine Box geladen") : cabFile.getFileNameWithoutExtension();
}

juce::String AmpProcessor::getCabInfo() const
{
    if (const int t = (int) pCabType->load(); t > 0)
        return juce::String (ga::BuiltinCabs::getDescription (t - 1)) + " (eingebaut)";
    const juce::ScopedLock sl (statusLock);
    return cabFile == juce::File() ? juce::String ("Keine IR geladen: \"Box laden ...\" oder .wav hierher ziehen")
                                   : cabFile.getFileNameWithoutExtension();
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
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void AmpProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (params.state.getType()))
        return;

    auto state = juce::ValueTree::fromXml (*xml);
    const bool hasAmpType = state.getChildWithProperty ("id", ids::ampType).isValid();
    const bool hasCabType = state.getChildWithProperty ("id", ids::cabType).isValid();
    params.replaceState (state);

    const auto fileFrom = [&state] (const char* key)
    {
        const auto path = state.getProperty (key).toString();
        return juce::File::isAbsolutePath (path) ? juce::File (path) : juce::File();
    };
    const auto amp = fileFrom ("ampPath");
    const auto cab = fileFrom ("cabPath");

    // Zustaende aus Phase 1 kennen noch keine eingebauten Amps/Boxen: dort war die Datei aktiv.
    if (! hasAmpType && amp.existsAsFile())
        setParam (ids::ampType, 0.0f);
    if (! hasCabType && cab.existsAsFile())
        setParam (ids::cabType, 0.0f);

    // Dateien immer laden, damit "Eigenes Capture"/"Eigene IR" sie wieder findet.
    // Das aktive Capture stellt ampType danach auf 0; war ein eingebauter Amp aktiv, wird er wiederhergestellt.
    const int ampTypeWanted = (int) pAmpType->load();
    if (amp.existsAsFile())
    {
        const juce::ScopedLock sl (statusLock);
        ampFile = amp;
    }
    if (amp.existsAsFile() && ampTypeWanted == 0)
        loadAmpModel (amp);

    {
        const juce::ScopedLock sl (statusLock);
        cabFile = cab.existsAsFile() ? cab : juce::File();
    }
    loadedCab = -1;
    handleAsyncUpdate(); // laedt die gewaehlte Box (eingebaut oder cabFile)
    applyParameters();
}

juce::AudioProcessorEditor* AmpProcessor::createEditor()
{
    return new AmpEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AmpProcessor();
}
