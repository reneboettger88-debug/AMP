#include "AmpEngine.h"

namespace ga
{
// ============================================================================
// NoiseGate
// ============================================================================
void NoiseGate::prepare (double sampleRate) noexcept
{
    sr = sampleRate;
    attackCoeff = (float) std::exp (-1.0 / (0.001 * sr));   // Huellkurve steigt in ~1 ms
    releaseCoeff = (float) std::exp (-1.0 / (0.050 * sr));  // und faellt in ~50 ms
    openStep = (float) (1.0 / (0.0005 * sr));               // Gate oeffnet in 0,5 ms
    closeStep = (float) (1.0 / (0.060 * sr));               // und schliesst in 60 ms
    holdSamples = (int) (0.050 * sr);
    envelope = 0.0f;
    gain = 1.0f;
    open = true;
    holdCounter = holdSamples;
}

void NoiseGate::computeGains (const float* detector, float* gains, int n) noexcept
{
    if (! enabled.load (std::memory_order_relaxed))
    {
        std::fill (gains, gains + n, 1.0f);
        gain = 1.0f;
        open = true;
        return;
    }

    const float openLevel = juce::Decibels::decibelsToGain (thresholdDb.load (std::memory_order_relaxed));
    const float closeLevel = openLevel * 0.5f; // 6 dB Hysterese gegen Flattern

    for (int i = 0; i < n; ++i)
    {
        const float a = std::abs (detector[i]);
        const float c = a > envelope ? attackCoeff : releaseCoeff;
        envelope = a + c * (envelope - a);

        if (envelope >= openLevel)
        {
            open = true;
            holdCounter = holdSamples;
        }
        else if (open && envelope < closeLevel)
        {
            if (--holdCounter <= 0)
                open = false;
        }

        gain = open ? juce::jmin (1.0f, gain + openStep) : juce::jmax (0.0f, gain - closeStep);
        gains[i] = gain;
    }
}

// ============================================================================
// ToneStack
// ============================================================================
void ToneStack::prepare (double sampleRate) noexcept
{
    sr = sampleRate;
    for (auto* f : { &bassF, &midF, &trebleF, &presF })
    {
        f->coefficients = new juce::dsp::IIR::Coefficients<float> (1, 0, 0, 1, 0, 0);
        f->reset();
    }
    dirty = true;
    update();
}

void ToneStack::setGainsDb (float bass, float middle, float treble, float presence) noexcept
{
    const float n[4] = { bass, middle, treble, presence };
    for (int i = 0; i < 4; ++i)
    {
        if (n[i] != g[i])
        {
            g[i] = n[i];
            dirty = true;
        }
    }
}

void ToneStack::update() noexcept
{
    if (! dirty)
        return;
    dirty = false;

    using AC = juce::dsp::IIR::ArrayCoefficients<float>;
    const auto lin = [] (float db) { return juce::Decibels::decibelsToGain (db); };

    // ArrayCoefficients rechnen ohne Speicher anzufordern, daher im Audio-Thread erlaubt.
    *bassF.coefficients = AC::makeLowShelf (sr, 120.0f, 0.707f, lin (g[0]));
    *midF.coefficients = AC::makePeakFilter (sr, 750.0f, 0.8f, lin (g[1]));
    *trebleF.coefficients = AC::makeHighShelf (sr, 2500.0f, 0.707f, lin (g[2]));
    *presF.coefficients = AC::makePeakFilter (sr, 5000.0f, 0.7f, lin (g[3]));
}

void ToneStack::process (float* data, int n) noexcept
{
    update();
    for (int i = 0; i < n; ++i)
    {
        float x = data[i];
        x = bassF.processSample (x);
        x = midF.processSample (x);
        x = trebleF.processSample (x);
        x = presF.processSample (x);
        data[i] = x;
    }
}

// ============================================================================
// AmpEngine
// ============================================================================
AmpEngine::AmpEngine() = default;
AmpEngine::~AmpEngine() = default;

void AmpEngine::prepare (double newSampleRate, int maxBlockSize)
{
    sampleRate = newSampleRate;
    maxBlock = juce::jmax (1, maxBlockSize);

    work.assign ((size_t) maxBlock, 0.0f);
    gateGains.assign ((size_t) maxBlock, 1.0f);

    gate.prepare (sampleRate);
    tone.prepare (sampleRate);
    {
        const juce::SpinLock::ScopedLockType cabGuard (cabLock);
        cab.prepare ({ sampleRate, (juce::uint32) maxBlock, 1 });
    }
    builtin.prepare (sampleRate, maxBlock);

    inGain.reset (sampleRate, 0.02);
    outGain.reset (sampleRate, 0.02);
    inGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (getEffectiveInputGainDb()));
    outGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (masterDb.load() + getOutputTrimDb()));

    const juce::SpinLock::ScopedLockType lock (modelLock);
    if (model != nullptr)
        model->prepare (sampleRate, maxBlock);
    modelLatency = model != nullptr ? model->getLatencySamples() : 0;
}

void AmpEngine::reset() noexcept
{
    {
        const juce::SpinLock::ScopedLockType cabGuard (cabLock);
        cab.reset();
    }
    builtin.reset();
    tone.prepare (sampleRate);
    gate.prepare (sampleRate);
}

float AmpEngine::getEffectiveInputGainDb() const noexcept
{
    float db = inputGainDb.load();
    if (ampType.load() == 0 && calibrate.load() && modelHasInputLevel.load())
        db += interfaceLevelDbu.load() - modelInputDbu.load();
    return db;
}

float AmpEngine::getOutputTrimDb() const noexcept
{
    // Wie im NAM-Plugin: Modelle auf ca. -18 dB Lautheit angleichen.
    // Eingebaute Amps sind bereits auf diese Lautheit abgestimmt.
    if (ampType.load() == 0 && normalize.load() && modelHasLoudness.load())
        return -18.0f - modelLoudnessDb.load();
    return 0.0f;
}

std::unique_ptr<NamModel> AmpEngine::swapModel (std::unique_ptr<NamModel> newModel)
{
    const bool loaded = newModel != nullptr;
    const float inDbu = loaded ? (float) newModel->getInputLevelDbu() : 0.0f;
    const float loud = loaded ? (float) newModel->getLoudnessDb() : 0.0f;
    const bool hasIn = loaded && newModel->hasInputLevel();
    const bool hasLoud = loaded && newModel->hasLoudness();

    {
        const juce::SpinLock::ScopedLockType lock (modelLock);
        std::swap (model, newModel);
        modelInputDbu = inDbu;
        modelLoudnessDb = loud;
        modelHasInputLevel = hasIn;
        modelHasLoudness = hasLoud;
        modelLoaded = loaded;
        modelLatency = model != nullptr ? model->getLatencySamples() : 0;
    }
    return newModel; // das alte Modell; wird vom Aufrufer ausserhalb des Audio-Threads freigegeben
}

namespace
{
/** Liest eine IR, macht sie mono und skaliert sie auf Energie 1.
    So bleibt die Lautstaerke beim Wechsel der Box ungefaehr gleich (JUCEs eigene
    Normalisierung macht kurze IRs sehr leise). */
bool readImpulse (std::unique_ptr<juce::AudioFormatReader> reader, juce::AudioBuffer<float>& ir, double& rate)
{
    if (reader == nullptr || reader->lengthInSamples <= 0)
        return false;

    const int len = (int) std::min<long long> (reader->lengthInSamples, (long long) (reader->sampleRate * 2.0)); // max. 2 s
    juce::AudioBuffer<float> raw ((int) reader->numChannels, len);
    reader->read (&raw, 0, len, 0, true, true);
    rate = reader->sampleRate;

    ir.setSize (1, len);
    ir.clear();
    for (int ch = 0; ch < raw.getNumChannels(); ++ch)
        ir.addFrom (0, 0, raw, ch, 0, len, 1.0f / (float) raw.getNumChannels());

    double energy = 0.0;
    for (int i = 0; i < len; ++i)
        energy += (double) ir.getSample (0, i) * ir.getSample (0, i);
    if (energy <= 1.0e-12)
        return false;

    ir.applyGain ((float) (1.0 / std::sqrt (energy)));
    return true;
}
} // namespace

bool AmpEngine::loadImpulseResponse (std::unique_ptr<juce::InputStream> stream)
{
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatReader> reader (wav.createReaderFor (stream.release(), true));

    juce::AudioBuffer<float> ir;
    double rate = 48000.0;
    if (! readImpulse (std::move (reader), ir, rate))
        return false;

    const juce::SpinLock::ScopedLockType cabGuard (cabLock); // siehe cabLock in AmpEngine.h
    cab.loadImpulseResponse (std::move (ir), rate, juce::dsp::Convolution::Stereo::no, juce::dsp::Convolution::Trim::yes,
                             juce::dsp::Convolution::Normalise::no);
    irLoaded = true;
    return true;
}

bool AmpEngine::loadImpulseResponse (const juce::File& wavFile)
{
    return loadImpulseResponse (std::unique_ptr<juce::InputStream> (wavFile.createInputStream()));
}

bool AmpEngine::loadImpulseResponse (const void* wavData, size_t size)
{
    return loadImpulseResponse (std::make_unique<juce::MemoryInputStream> (wavData, size, false));
}

void AmpEngine::loadImpulseResponse (juce::AudioBuffer<float>&& ir, double irSampleRate)
{
    const juce::SpinLock::ScopedLockType cabGuard (cabLock);
    cab.loadImpulseResponse (std::move (ir), irSampleRate, juce::dsp::Convolution::Stereo::no, juce::dsp::Convolution::Trim::no,
                             juce::dsp::Convolution::Normalise::yes);
    irLoaded = true;
}

void AmpEngine::clearImpulseResponse()
{
    irLoaded = false;
}

void AmpEngine::process (const float* in, float* out, int numSamples) noexcept
{
    for (int pos = 0; pos < numSamples; pos += maxBlock)
    {
        const int n = juce::jmin (maxBlock, numSamples - pos);
        processChunk (in + pos, out + pos, n);
    }
}

void AmpEngine::processChunk (const float* in, float* out, int n) noexcept
{
    float* x = work.data();

    // 1. Eingang + Kalibrierung
    inGain.setTargetValue (juce::Decibels::decibelsToGain (getEffectiveInputGainDb()));
    for (int i = 0; i < n; ++i)
        x[i] = in[i] * inGain.getNextValue();
    inputMeter.push (x, n);

    // 2. Gate-Erkennung am sauberen Eingang
    gate.computeGains (x, gateGains.data(), n);

    // 3. Amp: eingebautes Modell oder NAM-Capture
    if (const int type = ampType.load (std::memory_order_relaxed); type > 0)
    {
        builtin.setVoicing (type - 1);
        builtin.process (x, n);
    }
    else
    {
        const juce::SpinLock::ScopedTryLockType lock (modelLock);
        if (lock.isLocked() && model != nullptr)
            model->process (x, x, n);
        // Ohne Modell (oder waehrend eines Tauschs) laeuft das Signal trocken durch.
    }

    // 4. Gate anwenden, 5. Tone-Stack
    juce::FloatVectorOperations::multiply (x, gateGains.data(), n);
    tone.process (x, n);

    // 6. Box-IR
    if (cabEnabled.load (std::memory_order_relaxed) && irLoaded.load (std::memory_order_relaxed))
    {
        float* chans[1] = { x };
        juce::dsp::AudioBlock<float> block (chans, 1, (size_t) n);
        const juce::SpinLock::ScopedLockType cabGuard (cabLock); // haelt nur so lange wie ein IR-Wechsel eingereiht wird
        cab.process (juce::dsp::ProcessContextReplacing<float> (block));
    }

    // 7. Master (+ Lautheitsangleichung)
    outGain.setTargetValue (juce::Decibels::decibelsToGain (masterDb.load() + getOutputTrimDb()));
    for (int i = 0; i < n; ++i)
        out[i] = x[i] * outGain.getNextValue();

    outputMeter.push (out, n);
}
} // namespace ga
