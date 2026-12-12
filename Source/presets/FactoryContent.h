#pragma once

#include <juce_core/juce_core.h>

/**
    Mitgelieferte Amps, Boxen und Presets.

    Alle Dateien liegen unter Factory/ im Projekt und werden als Binaerdaten in die EXE
    eingebaut, damit die App ohne Konto und ohne Internet sofort spielbereit ist.
    Herkunft und Lizenzen: Factory/CREDITS.md und Factory/LICENSES/.
*/
namespace ga::factory
{
struct AmpInfo
{
    const char* id;        // stabiler Schluessel fuer Presets und gespeicherten Zustand
    const char* name;      // Anzeige in der App
    const char* style;     // Clean, Crunch, Lead, High Gain
    const char* resource;  // Dateiname unter Factory/Amps
    const char* credit;    // Vorbild und Ersteller
};

struct CabInfo
{
    const char* id;
    const char* name;
    const char* resource;  // Dateiname unter Factory/Cabs
    const char* credit;
};

struct Preset
{
    const char* name;
    const char* style;
    const char* amp;       // AmpInfo::id
    const char* cab;       // CabInfo::id, "" = Box aus
    float gain, gate, bass, middle, treble, presence, master;
};

inline const AmpInfo amps[] = {
    { "us-twin",       "US Twin Clean",       "Clean",     "US-Twin-Clean.nam",        "Fender Twin Reverb, Normal Bright - Tim R (NAM_models, GPL-3.0)" },
    { "5152-clean",    "5152 Clean",          "Clean",     "5152-Clean.nam",           "Peavey 5150 II, Clean - Tim R (NAM_models, GPL-3.0)" },
    { "slo-clean",     "SLO Clean",           "Clean",     "SLO100-Clean.nam",         "Soldano SLO-100 - Lum / VoLum (MIT)" },
    { "ac15",          "Brit AC15 Top Boost", "Crunch",    "Brit-AC15-TopBoost.nam",   "Vox AC15 Top Boost - Phillipe P (NAM_models, GPL-3.0)" },
    { "texas",         "Texas Flood Blues",   "Crunch",    "TexasFlood-Blues.nam",     "Sebago Texas Flood - Lum / VoLum (MIT)" },
    { "minicat",       "Mini Cat Crunch",     "Crunch",    "MiniCat-Crunch.nam",       "Bad Cat Mini Cat - Lum / VoLum (MIT)" },
    { "jmp-crunch",    "JMP 2203 Crunch",     "Crunch",    "JMP2203-Crunch.nam",       "Marshall JMP 2203 (1976) - Lum / VoLum (MIT)" },
    { "jcm2k-crunch",  "JCM2000 Crunch",      "Crunch",    "Brit-JCM2000-Crunch.nam",  "Marshall JCM2000 - Tim R (NAM_models, GPL-3.0)" },
    { "od120",         "OD120 Crunch",        "Crunch",    "OD120-Crunch.nam",         "Orange OD120 (1975) - Lum / VoLum (MIT)" },
    { "jmp-lead",      "JMP 2203 Lead",       "Lead",      "JMP2203-Lead.nam",         "Marshall JMP 2203 (1976) - Lum / VoLum (MIT)" },
    { "jcm2k-lead",    "JCM2000 Lead",        "Lead",      "Brit-JCM2000-Lead.nam",    "Marshall JCM2000, Lead 2 - Tim R (NAM_models, GPL-3.0)" },
    { "slo-lead",      "SLO Lead",            "Lead",      "SLO100-Lead.nam",          "Soldano SLO-100 - Lum / VoLum (MIT)" },
    { "markiv",        "Mark IV Lead",        "Lead",      "MarkIV-Lead.nam",          "Mesa/Boogie Mark IV - Roman A (NAM_models, GPL-3.0)" },
    { "5150",          "5150 Boosted",        "High Gain", "5150-Boosted.nam",         "Peavey 5150 Block Letter, geboostet - Helga B (NAM_models, GPL-3.0)" },
    { "herbert",       "Herbert High Gain",   "High Gain", "Herbert-HighGain.nam",     "Diezel Herbert Mk1 - Lum / VoLum (MIT)" },
};

inline const CabInfo cabs[] = {
    { "1x12-bp",   "1x12 Black Panel",       "1x12-BlackPanel.wav", "Jester Dyne (freesound.org, CC0)" },
    { "2x12-bp",   "2x12 Black Panel",       "2x12-BlackPanel.wav", "Jester Dyne (freesound.org, CC0)" },
    { "1x12-ac15", "1x12 AC15",              "1x12-AC15.wav",       "Jester Dyne (freesound.org, CC0)" },
    { "2x12-aln",  "2x12 Alnico",            "2x12-Alnico.wav",     "Jester Dyne (freesound.org, CC0)" },
    { "4x12-cl",   "4x12 Classic",           "4x12-Classic.wav",    "Jester Dyne (freesound.org, CC0)" },
    { "4x12-gb",   "4x12 Greenback 1960AX",  "4x12-Greenback.wav",  "Jester Dyne, Emerald Pack (CC0)" },
    { "4x12-v30",  "4x12 Vintage 30",        "4x12-V30.wav",        "Jester Dyne, Brutal Pack (CC0)" },
};

// Master-Werte sind so gewaehlt, dass alle Presets mit "Lautheit angleichen" etwa gleich laut sind
// (gemessen mit tests/EngineTest --measure).
inline const Preset presets[] = {
    //  Name                 Stil         Amp             Box          Gain  Gate    Bass  Mid   Treb  Pres  Master
    { "US Clean",            "Clean",     "us-twin",      "2x12-bp",   0.0f, -75.0f, 0.0f, 0.0f, 0.0f, 0.0f, 19.5f },
    { "Jazz Clean",          "Clean",     "us-twin",      "1x12-bp",   0.0f, -75.0f, 2.0f, 0.0f, -3.0f, -2.0f, 23.5f },
    { "Modern Clean",        "Clean",     "5152-clean",   "4x12-v30",  0.0f, -72.0f, 0.0f, 0.0f, 1.0f, 1.0f, 6.0f },
    { "Boutique Clean",      "Clean",     "slo-clean",    "2x12-aln",  0.0f, -72.0f, 0.0f, 0.0f, 0.0f, 0.0f, 15.0f },
    { "Brit Chime",          "Crunch",    "ac15",         ""         , 0.0f, -70.0f, 0.0f, 1.0f, 0.0f, 0.0f, 6.0f },
    { "Texas Blues",         "Crunch",    "texas",        "2x12-bp",   0.0f, -68.0f, 0.0f, 1.5f, 0.0f, 0.0f, 5.5f },
    { "Boutique Crunch",     "Crunch",    "minicat",      "2x12-aln",  0.0f, -68.0f, 0.0f, 0.0f, 0.0f, 0.0f, 3.5f },
    { "Plexi Crunch",        "Crunch",    "jmp-crunch",   "4x12-gb",   0.0f, -65.0f, 0.0f, 0.0f, 0.0f, 0.0f, 2.5f },
    { "JCM Crunch",          "Crunch",    "jcm2k-crunch", "",   0.0f, -65.0f, 0.0f, 0.0f, 0.0f, 0.0f, -5.0f },
    { "Orange Crunch",       "Crunch",    "od120",        "4x12-v30",  0.0f, -65.0f, 0.0f, 1.0f, 0.0f, 0.0f, -0.5f },
    { "Plexi Lead",          "Lead",      "jmp-lead",     "4x12-gb",   0.0f, -62.0f, 0.0f, 1.5f, 0.0f, 1.0f, 2.0f },
    { "JCM Lead",            "Lead",      "jcm2k-lead",   "",   0.0f, -60.0f, 0.0f, 1.0f, 0.0f, 0.0f, -4.0f },
    { "SLO Lead",            "Lead",      "slo-lead",     "4x12-v30",  0.0f, -60.0f, 0.0f, 1.0f, 0.0f, 1.0f, -5.5f },
    { "Mark IV Lead",        "Lead",      "markiv",       "",  0.0f, -58.0f, 0.0f, 0.0f, 0.0f, 0.0f, -6.0f },
    { "5150 Rhythm",         "High Gain", "5150",         "4x12-v30",  0.0f, -55.0f, 1.0f, -1.5f, 0.0f, 0.0f, 1.0f },
    { "Herbert Modern",      "High Gain", "herbert",      "4x12-v30",  0.0f, -55.0f, 0.0f, -1.0f, 0.0f, 0.0f, -4.0f },
};

inline constexpr int numAmps = (int) std::size (amps);
inline constexpr int numCabs = (int) std::size (cabs);
inline constexpr int numPresets = (int) std::size (presets);

inline const AmpInfo* findAmp (const juce::String& id)
{
    for (auto& a : amps)
        if (id == a.id)
            return &a;
    return nullptr;
}

inline const CabInfo* findCab (const juce::String& id)
{
    for (auto& c : cabs)
        if (id == c.id)
            return &c;
    return nullptr;
}

/** Liefert die eingebauten Bytes einer Datei aus Factory/ (nullptr, wenn nicht eingebaut). */
const char* getResource (const char* fileName, int& size);
} // namespace ga::factory
