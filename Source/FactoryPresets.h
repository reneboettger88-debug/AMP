#pragma once

namespace ga
{
/** Werks-Presets: eingebauter Amp + eingebaute Box + Reglerstellungen. */
struct FactoryPreset
{
    const char* name;
    int amp; // Index in BuiltinAmp
    int cab; // Index in BuiltinCabs
    float gain, gateDb;
    bool gateOn;
    float bass, middle, treble, presence, master;
};

// clang-format off
inline constexpr FactoryPreset factoryPresets[] = {
    //  Name                 Amp Box  Gain   Gate  an     Bass Mid  Treb Pres Master
    { "Clean Glas",           0,  0,   0.0f, -75.0f, false, 1.0f, 0.0f, 2.0f, 1.0f, 0.0f },
    { "Funk Clean",           0,  0,  -4.0f, -70.0f, true, -2.0f, 2.0f, 3.0f, 2.0f, 0.0f },
    { "Blues Breakup",        1,  4,   3.0f, -70.0f, true,  0.0f, 1.0f, 0.0f, 0.0f, 0.0f },
    { "Chime Pop",            2,  1,   0.0f, -70.0f, true, -1.0f, 0.0f, 1.0f, 2.0f, 0.0f },
    { "Classic Rock",         3,  2,   2.0f, -65.0f, true,  1.0f, 1.0f, 0.0f, 1.0f, 0.0f },
    { "Hardrock Lead",        4,  2,   4.0f, -60.0f, true,  0.0f, 2.0f, 0.0f, 2.0f, 0.0f },
    { "Modern Metal",         5,  3,   2.0f, -55.0f, true,  1.0f, -1.0f, 1.0f, 2.0f, 0.0f },
    { "Djent Tight",          5,  3,  -2.0f, -52.0f, true, -3.0f, 1.0f, 2.0f, 3.0f, 0.0f },
};
// clang-format on

inline constexpr int numFactoryPresets = (int) (sizeof (factoryPresets) / sizeof (factoryPresets[0]));
} // namespace ga
