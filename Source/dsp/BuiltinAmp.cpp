#include "BuiltinAmp.h"

namespace ga
{
namespace
{
// clang-format off
//  name, description,
//  tightHz, brightHz, brightDb, driveDb, stages, stageGainDb, bias, stageLpHz,
//  bassDb, midHz, midDb, midQ, trebleDb, powerDrive, outDb, defaultCab
const AmpVoicing voicings[] = {
    { "US Clean", "Glasklar mit viel Headroom und ausgehoehlten Mitten, Stil amerikanischer Clean-Combos",
      60.0f, 3000.0f, 4.0f, -6.0f, 1, 0.0f, 0.05f, 12000.0f,
      3.0f, 500.0f, -5.0f, 0.7f, 3.0f, 1.2f, 11.5f, 0 },
    { "Tweed Breakup", "Warm und mittig, bricht frueh in kehlige Verzerrung auf, Stil der 50er-Combos",
      70.0f, 2500.0f, 1.0f, 6.0f, 2, 6.0f, 0.15f, 7000.0f,
      2.0f, 900.0f, 3.0f, 0.8f, -1.0f, 2.5f, -2.8f, 4 },
    { "Brit Chime", "Glockig, perlende obere Mitten, komprimierte Class-A-Endstufe, Stil britischer 60er-Combos",
      90.0f, 2500.0f, 3.0f, 4.0f, 2, 8.0f, 0.10f, 9000.0f,
      -2.0f, 2000.0f, 3.0f, 0.9f, 3.0f, 3.0f, 0.0f, 1 },
    { "Brit Crunch", "Klassischer Rock-Crunch mit kraeftigem Mittenbuckel, Stil britischer Stacks der 60er/70er",
      90.0f, 2000.0f, 3.0f, 10.0f, 2, 12.0f, 0.20f, 7500.0f,
      0.0f, 800.0f, 4.0f, 0.8f, 1.0f, 2.0f, -3.0f, 2 },
    { "Brit Hi-Gain", "Heisser Hardrock-Lead, stramme Baesse und vorlaute Mitten, Stil britischer 80er-Stacks",
      130.0f, 2000.0f, 2.0f, 14.0f, 3, 14.0f, 0.25f, 6500.0f,
      -1.0f, 900.0f, 5.0f, 0.9f, 2.0f, 1.8f, -2.5f, 2 },
    { "US Hi-Gain", "Modernes Metal-Brett: tiefe Baesse, ausgehoehlte Mitten, viel Saettigung, Stil amerikanischer High-Gain-Tops",
      110.0f, 2500.0f, 1.0f, 18.0f, 3, 16.0f, 0.20f, 6000.0f,
      4.0f, 650.0f, -6.0f, 0.8f, 3.0f, 2.0f, 0.0f, 3 },
};
// clang-format on

constexpr int numVoicings = (int) (sizeof (voicings) / sizeof (voicings[0]));

double dbToGain (double db) { return std::pow (10.0, db / 20.0); }
} // namespace

int BuiltinAmp::getNumVoicings() noexcept { return numVoicings; }

const AmpVoicing& BuiltinAmp::getVoicing (int index) noexcept
{
    return voicings[juce::jlimit (0, numVoicings - 1, index)];
}

void BuiltinAmp::prepare (double sampleRate, int maxBlockSize)
{
    baseRate = sampleRate;
    oversampler.initProcessing ((size_t) juce::jmax (1, maxBlockSize));
    osRate = baseRate * (double) oversampler.getOversamplingFactor();
    updateCoefficients();
    reset();
}

void BuiltinAmp::reset() noexcept
{
    oversampler.reset();
    for (auto* b : { &tight, &bright, &bass, &mid, &treble, &outHp })
        b->reset();
    for (int i = 0; i < 3; ++i)
    {
        coupling[i].reset();
        miller[i].reset();
    }
}

void BuiltinAmp::setVoicing (int index) noexcept
{
    index = juce::jlimit (0, numVoicings - 1, index);
    if (index == current)
        return;
    current = index;
    updateCoefficients();
    reset(); // Zustaende der alten Abstimmung wuerden sonst knacken
}

void BuiltinAmp::updateCoefficients() noexcept
{
    const auto& v = voicings[current];
    tight.highPass (osRate, v.tightHz, 0.707);
    bright.highShelf (osRate, v.brightHz, v.brightDb);
    bass.lowShelf (osRate, 120.0, v.bassDb);
    mid.peak (osRate, v.midHz, v.midQ, v.midDb);
    treble.highShelf (osRate, 3000.0, v.trebleDb);
    outHp.highPass (osRate, 40.0, 0.707);

    for (int i = 0; i < 3; ++i)
    {
        // Koppelkondensatoren hinter den Stufen: erst sehr tief, dann strammer (wie bei High-Gain-Vorstufen)
        coupling[i].setFrequency (osRate, i == 0 ? 15.0 : v.tightHz * 0.6);
        miller[i].setFrequency (osRate, v.stageLpHz);
    }

    stages = juce::jlimit (1, 3, v.stages);
    drive = dbToGain (v.driveDb);
    stageGain = dbToGain (v.stageGainDb);
    bias = v.bias;
    biasOffset = std::tanh (bias);
    power = v.powerDrive;
    powerNorm = 1.0 / std::tanh (power);
    outGain = dbToGain (v.outDb);
}

void BuiltinAmp::process (float* data, int n) noexcept
{
    float* chans[1] = { data };
    juce::dsp::AudioBlock<float> block (chans, 1, (size_t) n);
    auto up = oversampler.processSamplesUp (block);
    float* u = up.getChannelPointer (0);
    const int m = (int) up.getNumSamples();

    for (int i = 0; i < m; ++i)
    {
        double x = tight.process ((double) u[i]);
        x = bright.process (x) * drive;

        // Vorstufen: asymmetrische Roehrenkennlinie, Koppel-Hochpass, Miller-Tiefpass
        for (int s = 0; s < stages; ++s)
        {
            if (s > 0)
                x *= stageGain;
            x = std::tanh (x + bias) - biasOffset;
            x = coupling[s].highPass (x);
            x = miller[s].lowPass (x);
        }

        // Klangregelung des Amps, dann Endstufe
        x = treble.process (mid.process (bass.process (x)));
        x = std::tanh (x * power) * powerNorm;
        u[i] = (float) (outHp.process (x) * outGain);
    }

    oversampler.processSamplesDown (block);
}
} // namespace ga
