#include "NamModel.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <stdexcept>

#include "NAM/dsp.h"
#include "NAM/get_dsp.h"
#include "ResamplerShim.h"

namespace ga
{
NamModel::~NamModel() = default;

std::unique_ptr<NamModel> NamModel::finishLoad (std::unique_ptr<NamModel> m, std::string& error)
{
    if (m->model == nullptr)
    {
        error = "Modell konnte nicht gelesen werden.";
        return nullptr;
    }

    if (m->model->NumInputChannels() != 1 || m->model->NumOutputChannels() != 1)
    {
        error = "Nur Mono-Modelle (1 Ein-, 1 Ausgang) werden unterstuetzt.";
        return nullptr;
    }

    const auto expected = m->model->GetExpectedSampleRate();
    m->modelSampleRate = expected > 0.0 ? expected : 48000.0;

    m->inputLevelKnown = m->model->HasInputLevel();
    if (m->inputLevelKnown)
        m->inputLevelDbu = m->model->GetInputLevel();

    m->loudnessKnown = m->model->HasLoudness();
    if (m->loudnessKnown)
        m->loudnessDb = m->model->GetLoudness();

    return m;
}

std::unique_ptr<NamModel> NamModel::load (const std::string& path, std::string& error)
{
    try
    {
        std::unique_ptr<NamModel> m (new NamModel());
        m->model = nam::get_dsp (std::filesystem::u8path (path));
        const auto stem = std::filesystem::u8path (path).stem().u8string();
        m->name.assign (stem.begin(), stem.end());
        return finishLoad (std::move (m), error);
    }
    catch (const std::exception& e)
    {
        error = e.what();
    }
    catch (...)
    {
        error = "Unbekannter Fehler beim Laden.";
    }
    return nullptr;
}

std::unique_ptr<NamModel> NamModel::loadFromMemory (const char* data, size_t size, const std::string& name,
                                                    std::string& error)
{
    try
    {
        std::unique_ptr<NamModel> m (new NamModel());
        const auto json = nlohmann::json::parse (data, data + size);
        m->model = nam::get_dsp (json);
        m->name = name;
        return finishLoad (std::move (m), error);
    }
    catch (const std::exception& e)
    {
        error = e.what();
    }
    catch (...)
    {
        error = "Unbekannter Fehler beim Laden.";
    }
    return nullptr;
}

void NamModel::prepare (double deviceSampleRate, int maxBlockSize)
{
    preparedBlockSize = std::max (1, maxBlockSize);

    const bool rateMatches = std::abs (deviceSampleRate - modelSampleRate) < 0.5;
    resampling = ! rateMatches && ! model->SupportsArbitrarySampleRate();

    if (resampling)
    {
        // Das Modell laeuft intern mit seiner Trainingsrate, aussen mit der Geraeterate.
        const auto ratio = modelSampleRate / deviceSampleRate;
        const int innerBlock = (int) std::ceil (preparedBlockSize * ratio) + 64;

        model->Reset (modelSampleRate, innerBlock);
        resampler = std::make_unique<Resampler> (modelSampleRate);
        resampler->Reset (deviceSampleRate, preparedBlockSize);
        latencySamples = resampler->GetLatency();
    }
    else
    {
        model->Reset (rateMatches ? modelSampleRate : deviceSampleRate, preparedBlockSize);
        resampler.reset();
        latencySamples = 0;
    }

    scratchIn.assign ((size_t) preparedBlockSize, 0.0f);
    scratchOut.assign ((size_t) preparedBlockSize, 0.0f);
}

void NamModel::runModel (float** in, float** out, int n) noexcept
{
    model->process (in, out, n);
}

void NamModel::process (const float* in, float* out, int numSamples) noexcept
{
    numSamples = std::min (numSamples, preparedBlockSize);
    std::copy (in, in + numSamples, scratchIn.data());

    float* inPtr[1] = { scratchIn.data() };
    float* outPtr[1] = { scratchOut.data() };

    if (resampling)
        resampler->ProcessBlock (inPtr, outPtr, numSamples,
                                 [this] (float** i, float** o, int n) { runModel (i, o, n); });
    else
        runModel (inPtr, outPtr, numSamples);

    std::copy (scratchOut.data(), scratchOut.data() + numSamples, out);
}
} // namespace ga
