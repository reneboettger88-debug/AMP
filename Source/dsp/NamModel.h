#pragma once

#include <memory>
#include <string>
#include <vector>

namespace nam { class DSP; }
namespace dsp { template <typename T, int NCHANS, size_t A> class ResamplingContainer; }

namespace ga
{
/**
    Ein geladenes NAM-Capture (.nam) samt Samplerate-Anpassung.

    Laden und prepare() laufen ausserhalb des Audio-Threads.
    process() ist echtzeitsicher, solange prepare() vorher mit der
    passenden Samplerate und Blockgroesse aufgerufen wurde.
*/
class NamModel
{
public:
    ~NamModel();

    /** Laedt eine .nam-Datei. Gibt nullptr zurueck und fuellt error, wenn das nicht klappt. */
    static std::unique_ptr<NamModel> load (const std::string& path, std::string& error);

    /** Laedt ein .nam aus dem Speicher (z. B. aus den eingebauten Factory-Daten). */
    static std::unique_ptr<NamModel> loadFromMemory (const char* data, size_t size, const std::string& name,
                                                     std::string& error);

    /** Bereitet das Modell auf die Geraete-Samplerate vor (nicht echtzeitsicher). */
    void prepare (double deviceSampleRate, int maxBlockSize);

    /** Mono-Verarbeitung, in und out duerfen gleich sein. numSamples <= maxBlockSize. */
    void process (const float* in, float* out, int numSamples) noexcept;

    const std::string& getName() const noexcept { return name; }
    double getModelSampleRate() const noexcept { return modelSampleRate; }
    bool isResampling() const noexcept { return resampling; }
    int getLatencySamples() const noexcept { return latencySamples; }

    bool hasInputLevel() const noexcept { return inputLevelKnown; }
    double getInputLevelDbu() const noexcept { return inputLevelDbu; }
    bool hasLoudness() const noexcept { return loudnessKnown; }
    double getLoudnessDb() const noexcept { return loudnessDb; }

private:
    NamModel() = default;
    static std::unique_ptr<NamModel> finishLoad (std::unique_ptr<NamModel> m, std::string& error);
    void runModel (float** in, float** out, int n) noexcept;

    using Resampler = dsp::ResamplingContainer<float, 1, 12>;

    std::unique_ptr<nam::DSP> model;
    std::unique_ptr<Resampler> resampler;
    std::vector<float> scratchIn, scratchOut;

    std::string name;
    double modelSampleRate = 48000.0;
    bool resampling = false;
    int latencySamples = 0;
    int preparedBlockSize = 0;

    bool inputLevelKnown = false, loudnessKnown = false;
    double inputLevelDbu = 0.0, loudnessDb = 0.0;
};
} // namespace ga
