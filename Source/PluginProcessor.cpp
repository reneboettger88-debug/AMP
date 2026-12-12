#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace ids
{
static const juce::String input = "input", gateOn = "gateOn", gate = "gate", bass = "bass", middle = "middle",
                          treble = "treble", presence = "presence", master = "master", cabOn = "cabOn",
                          normalize = "normalize", calibrate = "calibrate", interfaceDbu = "interfaceDbu",
                          inputChannel = "inputChannel";
}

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

    applyParameters();
    engine.prepare (48000.0, 512);
}

AmpProcessor::~AmpProcessor()
{
    loader.removeAllJobs (true, 5000);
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

        const juce::ScopedLock sl (statusLock);
        ampFile = file;
        ampInfo = info;
        lastError.clear();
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
        const juce::ScopedLock sl (statusLock);
        cabFile = file;
        lastError.clear();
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
    if (onStatusChanged)
        onStatusChanged();
}

juce::String AmpProcessor::getAmpName() const
{
    const juce::ScopedLock sl (statusLock);
    return ampFile == juce::File() ? juce::String ("Kein Amp geladen") : ampFile.getFileNameWithoutExtension();
}

juce::String AmpProcessor::getAmpInfo() const
{
    const juce::ScopedLock sl (statusLock);
    return ampInfo;
}

juce::String AmpProcessor::getCabName() const
{
    const juce::ScopedLock sl (statusLock);
    return cabFile == juce::File() ? juce::String ("Keine Box geladen") : cabFile.getFileNameWithoutExtension();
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
    params.replaceState (state);

    const auto fileFrom = [&state] (const char* key)
    {
        const auto path = state.getProperty (key).toString();
        return juce::File::isAbsolutePath (path) ? juce::File (path) : juce::File();
    };
    const auto amp = fileFrom ("ampPath");
    const auto cab = fileFrom ("cabPath");
    if (amp.existsAsFile())
        loadAmpModel (amp);
    if (cab.existsAsFile())
        loadCabImpulse (cab);
}

juce::AudioProcessorEditor* AmpProcessor::createEditor()
{
    return new AmpEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AmpProcessor();
}
