// Offline-Test der Audio-Engine: laedt Beispiel-Modelle aus NeuralAmpModelerCore,
// schickt eine Gitarrenaufnahme durch die komplette Kette und prueft das Ergebnis.
// Kein Audiogeraet noetig. Rueckgabewert 0 = alles bestanden.

#include <chrono>
#include <cstdio>

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>

#include "dsp/AmpEngine.h"
#include "dsp/BuiltinCabs.h"
#include "presets/FactoryContent.h"

namespace
{
int failures = 0;

void check (bool ok, const juce::String& what)
{
    std::printf ("  [%s] %s\n", ok ? " OK " : "FAIL", what.toRawUTF8());
    if (! ok)
        ++failures;
}

float rmsOf (const std::vector<float>& v, size_t from = 0)
{
    double s = 0;
    for (size_t i = from; i < v.size(); ++i)
        s += (double) v[i] * v[i];
    return v.size() > from ? (float) std::sqrt (s / double (v.size() - from)) : 0.0f;
}

bool allFinite (const std::vector<float>& v)
{
    for (auto x : v)
        if (! std::isfinite (x))
            return false;
    return true;
}

std::vector<float> loadGuitar()
{
    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    const juce::File f (juce::String (GA_NAM_AUDIO) + "/input.wav");
    std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (f));
    if (reader == nullptr)
        return {};
    const int n = (int) std::min<long long> (reader->lengthInSamples, 48000LL * 4); // max. 4 s
    juce::AudioBuffer<float> buf ((int) reader->numChannels, n);
    reader->read (&buf, 0, n, 0, true, true);
    return std::vector<float> (buf.getReadPointer (0), buf.getReadPointer (0) + n);
}

std::vector<float> render (ga::AmpEngine& e, const std::vector<float>& in, int block, double& realtimeFactor, double rate)
{
    std::vector<float> out (in.size());
    const auto t0 = std::chrono::steady_clock::now();
    for (size_t pos = 0; pos < in.size(); pos += (size_t) block)
    {
        const int n = (int) std::min<size_t> ((size_t) block, in.size() - pos);
        e.process (in.data() + pos, out.data() + pos, n);
    }
    const double secs = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
    realtimeFactor = (double) in.size() / rate / secs;
    return out;
}

juce::File writeTestIr()
{
    // Synthetische "Box": kurzer Tiefpass-Ausklang, 100 ms
    const double sr = 48000.0;
    juce::AudioBuffer<float> ir (1, 4800);
    juce::Random rnd (42);
    float lp = 0.0f;
    for (int i = 0; i < ir.getNumSamples(); ++i)
    {
        lp += 0.2f * ((rnd.nextFloat() * 2.0f - 1.0f) - lp);
        ir.setSample (0, i, lp * std::exp (-(float) i / 600.0f));
    }
    auto file = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("ga_test_ir.wav");
    file.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (file), sr, 1, 24, {}, 0));
    w->writeFromAudioSampleBuffer (ir, 0, ir.getNumSamples());
    return file;
}

/** Rendert ein Factory-Preset wie die App es tut und liefert den Ausgang. */
std::vector<float> renderPreset (const ga::factory::Preset& p, const std::vector<float>& guitar, bool& ok, juce::String& err)
{
    using namespace ga::factory;
    ok = false;
    const auto* amp = findAmp (p.amp);
    if (amp == nullptr) { err = "Amp-ID unbekannt"; return {}; }

    int size = 0;
    const char* data = getResource (amp->resource, size);
    if (data == nullptr) { err = juce::String ("Amp-Datei fehlt: ") + amp->resource; return {}; }

    std::string e;
    auto model = ga::NamModel::loadFromMemory (data, (size_t) size, amp->name, e);
    if (model == nullptr) { err = "Amp laedt nicht: " + juce::String (e); return {}; }

    ga::AmpEngine engine;
    engine.prepare (48000.0, 128);
    engine.prepareModel (*model);
    engine.swapModel (std::move (model));
    engine.setInputGainDb (p.gain);
    engine.setGate (true, p.gate);
    engine.setTone (p.bass, p.middle, p.treble, p.presence);
    engine.setMasterDb (p.master);
    engine.setNormalizeOutput (true);

    if (juce::String (p.cab).isNotEmpty())
    {
        const auto* cab = findCab (p.cab);
        if (cab == nullptr) { err = "Box-ID unbekannt"; return {}; }
        int cs = 0;
        const char* cd = getResource (cab->resource, cs);
        if (cd == nullptr) { err = juce::String ("Box-Datei fehlt: ") + cab->resource; return {}; }
        engine.loadImpulseResponse (cd, (size_t) cs);
        std::vector<float> silence (128, 0.0f), tmp (128);
        for (int i = 0; i < 40; ++i) { engine.process (silence.data(), tmp.data(), 128); juce::Thread::sleep (5); }
        engine.reset();
    }
    else
        engine.setCabEnabled (false);

    double rtf = 0;
    auto out = render (engine, guitar, 128, rtf, 48000.0);
    ok = allFinite (out);
    return out;
}

/** Anteil der Energie ueber 5 kHz: hoch = Capture ohne Box, niedrig = Box steckt schon drin. */
float highShare (const std::vector<float>& x)
{
    juce::dsp::IIR::Filter<float> hp;
    hp.coefficients = juce::dsp::IIR::Coefficients<float>::makeHighPass (48000.0, 5000.0f);
    double hi = 0, all = 0;
    for (auto v : x)
    {
        const float h = hp.processSample (v);
        hi += (double) h * h;
        all += (double) v * v;
    }
    return all > 0 ? (float) (hi / all) : 0.0f;
}

int measureFactory (const std::vector<float>& guitar)
{
    using namespace ga::factory;
    std::printf ("Amps ohne Box (Anteil > 5 kHz, Ausgang mit Lautheitsangleichung)\n");
    for (auto& a : amps)
    {
        int size = 0;
        const char* data = getResource (a.resource, size);
        std::string e;
        auto m = data ? ga::NamModel::loadFromMemory (data, (size_t) size, a.name, e) : nullptr;
        if (m == nullptr) { std::printf ("  %-22s FEHLER %s\n", a.name, e.c_str()); continue; }
        const bool loud = m->hasLoudness();
        ga::AmpEngine engine;
        engine.setGate (false, -70.0f);
        engine.prepare (48000.0, 128);
        engine.prepareModel (*m);
        engine.swapModel (std::move (m));
        engine.setCabEnabled (false);
        double rtf = 0;
        auto out = render (engine, guitar, 128, rtf, 48000.0);
        engine.setCabEnabled (true);
        int vs = 0;
        const char* vd = getResource ("4x12-V30.wav", vs);
        engine.loadImpulseResponse (vd, (size_t) vs);
        { std::vector<float> z (128, 0.0f), t (128); for (int i = 0; i < 40; ++i) { engine.process (z.data(), t.data(), 128); juce::Thread::sleep (5); } }
        engine.reset();
        auto withCab = render (engine, guitar, 128, rtf, 48000.0);
        std::printf ("  %-22s HF %5.1f %% (mit V30 %4.1f %%)  %6.1f dB RMS, mit Box %6.1f dB  Lautheit %s\n", a.name, 100.0f * highShare (out),
                     100.0f * highShare (withCab), juce::Decibels::gainToDecibels (rmsOf (out, out.size() / 4)),
                     juce::Decibels::gainToDecibels (rmsOf (withCab, withCab.size() / 4)), loud ? "ja" : "nein");
        if (false) std::printf ("%f", rtf);
        continue;
        std::printf ("  %-22s HF %5.1f %%  %6.1f dB RMS  Lautheit %s  %5.1fx Echtzeit\n", a.name, 100.0f * highShare (out),
                     juce::Decibels::gainToDecibels (rmsOf (out, out.size() / 4)), loud ? "ja  " : "nein", rtf);
    }
    std::printf ("\nPresets (Ausgang dB RMS, Ziel etwa -20 dB)\n");
    for (auto& p : presets)
    {
        bool ok = false;
        juce::String err;
        auto out = renderPreset (p, guitar, ok, err);
        std::printf ("  %-18s %s %6.1f dB  Spitze %6.1f dB\n", p.name, ok ? "  " : err.toRawUTF8(),
                     juce::Decibels::gainToDecibels (rmsOf (out, out.size() / 4)),
                     juce::Decibels::gainToDecibels (out.empty() ? 0.0f : juce::FloatVectorOperations::findMaximum (out.data(), (int) out.size())));
    }
    return 0;
}
} // namespace

int main (int argc, char** argv)
{
    std::setvbuf (stdout, nullptr, _IONBF, 0);
    std::printf ("GitarrenAmp Engine-Test\n");
    const auto guitar = loadGuitar();
    check (! guitar.empty(), "Gitarrenaufnahme geladen (" + juce::String ((int) guitar.size()) + " Samples)");
    if (guitar.empty())
        return 1;

    if (argc > 1 && juce::String (argv[1]) == "--measure")
        return measureFactory (guitar);

    // --- Mitgelieferte Presets ------------------------------------------------
    std::printf ("\nMitgelieferte Presets\n");
    for (auto& p : ga::factory::presets)
    {
        bool ok = false;
        juce::String err;
        auto out = renderPreset (p, guitar, ok, err);
        const float db = juce::Decibels::gainToDecibels (rmsOf (out, out.size() / 4));
        check (ok && db > -30.0f && db < -10.0f, juce::String (p.name) + ": " + (ok ? juce::String (db, 1) + " dB RMS" : err));
    }

    const juce::String models[] = { "A2.nam", "wavenet_a1_standard.nam", "lstm.nam", "slimmable_wavenet.nam" };
    const double rates[] = { 48000.0, 44100.0 };
    const int blocks[] = { 64, 128, 480 };

    for (auto& name : models)
    {
        const auto path = juce::String (GA_NAM_EXAMPLES) + "/" + name;
        std::string err;
        std::printf ("\nModell %s\n", name.toRawUTF8());

        for (double rate : rates)
        {
            for (int block : blocks)
            {
                auto model = ga::NamModel::load (path.toStdString(), err);
                if (model == nullptr)
                {
                    check (false, "Laden: " + juce::String (err));
                    break;
                }

                ga::AmpEngine engine;
                engine.setGate (false, -70.0f);
                engine.prepare (rate, block);
                engine.prepareModel (*model);
                const bool resampling = model->isResampling();
                engine.swapModel (std::move (model));

                double rtf = 0;
                auto out = render (engine, guitar, block, rtf, rate);
                const float inRms = rmsOf (guitar), outRms = rmsOf (out, out.size() / 4);
                check (allFinite (out) && outRms > 1e-4f && outRms < 10.0f,
                       juce::String (rate / 1000.0, 1) + " kHz, Puffer " + juce::String (block)
                           + (resampling ? " (umgerechnet)" : "") + ": Ausgang " + juce::String (juce::Decibels::gainToDecibels (outRms), 1)
                           + " dB RMS (Eingang " + juce::String (juce::Decibels::gainToDecibels (inRms), 1) + " dB), "
                           + juce::String (rtf, 1) + "x Echtzeit");
                check (rtf > 2.0, "  schnell genug fuer Echtzeit (> 2x auf diesem Rechner)");
            }
        }
    }

    // --- Box-IR -------------------------------------------------------------
    std::printf ("\nBox-IR\n");
    {
        std::string err;
        auto model = ga::NamModel::load ((juce::String (GA_NAM_EXAMPLES) + "/A2.nam").toStdString(), err);
        check (model != nullptr, "A2-Modell fuer den IR-Test geladen " + juce::String (err));
        if (model == nullptr)
            return 1;
        ga::AmpEngine engine;
        engine.setGate (false, -70.0f);
        engine.prepare (48000.0, 128);
        engine.prepareModel (*model);
        engine.swapModel (std::move (model));

        double rtf = 0;
        auto dry = render (engine, guitar, 128, rtf, 48000.0);

        engine.loadImpulseResponse (writeTestIr());
        // Die Faltung laedt im Hintergrund; ein paar stille Bloecke geben ihr Zeit.
        std::vector<float> silence (128, 0.0f), tmp (128);
        for (int i = 0; i < 50; ++i)
        {
            engine.process (silence.data(), tmp.data(), 128);
            juce::Thread::sleep (5);
        }
        engine.reset();
        auto wet = render (engine, guitar, 128, rtf, 48000.0);

        double diff = 0;
        for (size_t i = 0; i < dry.size(); ++i)
            diff += std::abs (dry[i] - wet[i]);
        check (engine.hasImpulseResponse() && allFinite (wet) && diff > 1.0, "IR veraendert den Klang, "
               + juce::String (rtf, 1) + "x Echtzeit mit Faltung");

        engine.setCabEnabled (false);
        engine.reset();
        auto bypass = render (engine, guitar, 128, rtf, 48000.0);
        double diff2 = 0;
        for (size_t i = 0; i < dry.size(); ++i)
            diff2 += std::abs (dry[i] - bypass[i]);
        check (diff2 < diff * 0.05, "Box aus = trockener Amp");
    }

    // --- Noise Gate ----------------------------------------------------------
    std::printf ("\nNoise Gate\n");
    {
        ga::AmpEngine engine;
        engine.prepare (48000.0, 128);
        engine.setGate (true, -60.0f);

        std::vector<float> hiss (48000);
        juce::Random rnd (7);
        for (auto& x : hiss)
            x = (rnd.nextFloat() * 2.0f - 1.0f) * 0.0003f; // ca. -73 dB Rauschen
        double rtf = 0;
        auto out = render (engine, hiss, 128, rtf, 48000.0);
        check (rmsOf (out, 24000) < 1e-6f, "Rauschen unter der Schwelle wird stumm geschaltet");

        auto play = render (engine, guitar, 128, rtf, 48000.0);
        check (rmsOf (play) > rmsOf (guitar) * 0.5f, "Gitarre ueber der Schwelle kommt durch");
    }

    // --- Tone-Stack ----------------------------------------------------------
    std::printf ("\nTone-Stack\n");
    {
        ga::AmpEngine engine;
        engine.setGate (false, -70.0f);
        engine.prepare (48000.0, 128);
        double rtf = 0;
        auto flat = render (engine, guitar, 128, rtf, 48000.0);
        engine.setTone (12.0f, 0.0f, 0.0f, 0.0f);
        engine.reset();
        auto boosted = render (engine, guitar, 128, rtf, 48000.0);
        check (rmsOf (boosted) > rmsOf (flat) * 1.05f, "Bass +12 dB macht das Signal kraeftiger");
    }

    // --- Pegelanzeige ---------------------------------------------------------
    std::printf ("\nPegelanzeige\n");
    {
        ga::AmpEngine engine;
        engine.setGate (false, -70.0f);
        engine.prepare (48000.0, 128);
        std::vector<float> loud (128, 1.2f), out (128);
        engine.process (loud.data(), out.data(), 128);
        check (engine.inputMeter.takePeak() > 1.1f && engine.inputMeter.clipped.load(), "Uebersteuerung wird erkannt");
        check (engine.inputMeter.takePeak() < 1e-9f, "Spitzenwert wird nach dem Abholen zurueckgesetzt");
    }

    // --- Eingebaute Amps ------------------------------------------------------
    const auto waitForIr = [] (ga::AmpEngine& e, int block)
    {
        // Die Faltung laedt im Hintergrund; ein paar stille Bloecke geben ihr Zeit.
        std::vector<float> silence ((size_t) block, 0.0f), tmp ((size_t) block);
        for (int i = 0; i < 50; ++i)
        {
            e.process (silence.data(), tmp.data(), block);
            juce::Thread::sleep (5);
        }
        e.reset();
    };

    std::printf ("\nEingebaute Amps (mit ihrer Standard-Box)\n");
    for (int a = 0; a < ga::BuiltinAmp::getNumVoicings(); ++a)
    {
        const auto& v = ga::BuiltinAmp::getVoicing (a);
        for (double rate : rates)
        {
            const int block = rate == 48000.0 ? 128 : 64;
            ga::AmpEngine engine;
            engine.setGate (false, -70.0f);
            engine.prepare (rate, block);
            engine.setAmpType (a + 1);
            engine.loadImpulseResponse (ga::BuiltinCabs::makeImpulseResponse (v.defaultCab, 48000.0), 48000.0);
            waitForIr (engine, block);

            double rtf = 0;
            auto out = render (engine, guitar, block, rtf, rate);
            const float db = juce::Decibels::gainToDecibels (rmsOf (out, out.size() / 4));
            check (engine.hasAmp() && allFinite (out) && db > -26.0f && db < -10.0f,
                   juce::String (v.name) + " + " + ga::BuiltinCabs::getName (v.defaultCab) + ", "
                       + juce::String (rate / 1000.0, 1) + " kHz/" + juce::String (block) + ": Ausgang "
                       + juce::String (db, 1) + " dB RMS (Ziel ca. -18), " + juce::String (rtf, 1) + "x Echtzeit");
            check (rtf > 2.0, "  schnell genug fuer Echtzeit");
        }
    }

    std::printf ("\nEingebaute Boxen\n");
    {
        std::vector<std::vector<float>> outs;
        for (int c = 0; c < ga::BuiltinCabs::getNumCabs(); ++c)
        {
            auto ir = ga::BuiltinCabs::makeImpulseResponse (c, 48000.0);
            bool finite = true;
            for (int i = 0; i < ir.getNumSamples(); ++i)
                finite = finite && std::isfinite (ir.getSample (0, i));

            ga::AmpEngine engine;
            engine.setGate (false, -70.0f);
            engine.prepare (48000.0, 128);
            engine.setAmpType (4); // Brit Crunch
            engine.loadImpulseResponse (std::move (ir), 48000.0);
            waitForIr (engine, 128);
            double rtf = 0;
            outs.push_back (render (engine, guitar, 128, rtf, 48000.0));
            check (finite && allFinite (outs.back()) && rmsOf (outs.back()) > 1e-3f,
                   juce::String (ga::BuiltinCabs::getName (c)) + ": IR gueltig, Ausgang "
                       + juce::String (juce::Decibels::gainToDecibels (rmsOf (outs.back())), 1) + " dB RMS");
        }

        // Jede Box muss anders klingen als jede andere (normierte Korrelation < 0,995)
        bool allDifferent = true;
        for (size_t i = 0; i < outs.size(); ++i)
            for (size_t j = i + 1; j < outs.size(); ++j)
            {
                double xy = 0, xx = 0, yy = 0;
                for (size_t k = 0; k < outs[i].size(); ++k)
                {
                    xy += (double) outs[i][k] * outs[j][k];
                    xx += (double) outs[i][k] * outs[i][k];
                    yy += (double) outs[j][k] * outs[j][k];
                }
                const double corr = xy / std::sqrt (xx * yy + 1e-30);
                if (corr > 0.995)
                {
                    allDifferent = false;
                    std::printf ("    zu aehnlich: %s / %s (%.4f)\n", ga::BuiltinCabs::getName ((int) i), ga::BuiltinCabs::getName ((int) j), corr);
                }
            }
        check (allDifferent, "Alle Boxen klingen unterschiedlich");
    }

    std::printf ("\nAmp-Wechsel im laufenden Betrieb\n");
    {
        ga::AmpEngine engine;
        engine.setGate (false, -70.0f);
        engine.prepare (48000.0, 128);
        std::vector<float> out (guitar.size());
        for (size_t pos = 0, blk = 0; pos < guitar.size(); pos += 128, ++blk)
        {
            engine.setAmpType ((int) (blk / 20) % (ga::BuiltinAmp::getNumVoicings() + 1)); // inkl. 0 = ohne Capture
            const int n = (int) std::min<size_t> (128, guitar.size() - pos);
            engine.process (guitar.data() + pos, out.data() + pos, n);
        }
        check (allFinite (out) && rmsOf (out) > 1e-3f, "Umschalten zwischen allen Amps ohne ungueltige Werte");
    }

    std::printf ("\n%s (%d Fehler)\n", failures == 0 ? "ALLES BESTANDEN" : "FEHLGESCHLAGEN", failures);
    return failures == 0 ? 0 : 1;
}
