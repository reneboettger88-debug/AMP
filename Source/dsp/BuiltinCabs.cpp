#include "BuiltinCabs.h"

#include <vector>

#include "Biquad.h"

namespace ga
{
namespace
{
struct CabVoicing
{
    const char* name;
    const char* description;
    double hpHz, hpQ;       // Tiefbass-Abfall, Q > 0,707 ergibt die Gehaeuseresonanz
    double resHz, resDb;    // Resonanzbuckel
    double lowMidHz, lowMidDb;
    double presHz, presDb;  // Hauptspitze des Konus
    double coneHz, coneDb;  // zweite Spitze oder Senke (Konus-Aufbrechen)
    double lpHz;            // Abfall nach oben (24 dB/Oktave)
    double openBack;        // Anteil der Rueckwelle bei offener Rueckwand
};

// clang-format off
const CabVoicing cabs[] = {
    { "1x12 Open Back", "Offener 1x12-Combo: luftig, wenig Tiefbass, klare Hoehen",
      80, 0.9,  110, 3.0,   400, -2.0,  2500, 4.0,  4200, -3.0,  5500, 0.25 },
    { "2x12 Open Back (Alnico)", "Offene 2x12 mit Alnico-Charakter: glockige Praesenz, weiche Mitten",
      75, 0.9,  100, 3.0,   800, 1.0,   2800, 5.0,  1400, 2.0,   6500, 0.20 },
    { "4x12 Closed (Vintage)", "Geschlossene 4x12 mit Vintage-25-W-Charakter: warme, dichte Mitten",
      70, 1.1,   95, 4.0,  1200, 3.0,   2200, 3.0,  3800, -4.0,  4800, 0.0 },
    { "4x12 Closed (Modern)", "Geschlossene 4x12 mit modernem 30-W-Charakter: druckvolle Baesse, bissige Hoehen",
      65, 1.2,   85, 5.0,   500, -3.0,  2600, 5.0,  4500, 2.0,   6000, 0.0 },
    { "2x10 Open Back (Tweed)", "Kleine offene 2x10: straff, mittig, frueher Hoehenabfall",
      100, 0.8, 140, 2.0,  1000, 3.0,   3000, 2.0,  5000, -3.0,  5000, 0.30 },
};
// clang-format on

constexpr int numCabs = (int) (sizeof (cabs) / sizeof (cabs[0]));
} // namespace

namespace BuiltinCabs
{
int getNumCabs() noexcept { return numCabs; }
const char* getName (int index) noexcept { return cabs[juce::jlimit (0, numCabs - 1, index)].name; }
const char* getDescription (int index) noexcept { return cabs[juce::jlimit (0, numCabs - 1, index)].description; }

juce::AudioBuffer<float> makeImpulseResponse (int index, double sr)
{
    const auto& c = cabs[juce::jlimit (0, numCabs - 1, index)];
    const int length = (int) (sr * 0.06); // 60 ms reichen fuer eine nah mikrofonierte Box

    Biquad chain[8];
    chain[0].highPass (sr, c.hpHz, c.hpQ);
    chain[1].peak (sr, c.resHz, 1.4, c.resDb);
    chain[2].peak (sr, c.lowMidHz, 0.9, c.lowMidDb);
    chain[3].peak (sr, c.presHz, 1.2, c.presDb);
    chain[4].peak (sr, c.coneHz, 2.0, c.coneDb);
    chain[5].lowPass (sr, c.lpHz, 0.707);
    chain[6].lowPass (sr, c.lpHz * 1.15, 0.9);
    chain[7].highPass (sr, 35.0, 0.707); // nichts unter 35 Hz

    std::vector<double> h ((size_t) length, 0.0);
    for (int i = 0; i < length; ++i)
    {
        double x = i == 0 ? 1.0 : 0.0;
        for (auto& b : chain)
            x = b.process (x);
        h[(size_t) i] = x;
    }

    // Offene Rueckwand: verzoegerte, gedaempfte, gegenphasige Rueckwelle (Kammfilter im Bass)
    if (c.openBack > 0.0)
    {
        const int d = juce::jmax (1, (int) (sr * 0.0009));
        OnePole lp;
        lp.setFrequency (sr, 1500.0);
        std::vector<double> back (h.size(), 0.0);
        for (size_t i = (size_t) d; i < h.size(); ++i)
            back[i] = lp.lowPass (h[i - (size_t) d]);
        for (size_t i = 0; i < h.size(); ++i)
            h[i] -= c.openBack * back[i];
    }

    // Kurze erste Reflexion vom Boden (nah mikrofoniert, daher leise)
    {
        const int d = (int) (sr * 0.0023);
        for (int i = length - 1; i >= d; --i)
            h[(size_t) i] += 0.12 * h[(size_t) (i - d)];
    }

    juce::AudioBuffer<float> ir (1, length);
    const int fade = length / 4;
    for (int i = 0; i < length; ++i)
    {
        double w = 1.0;
        if (i > length - fade)
            w = 0.5 * (1.0 + std::cos (juce::MathConstants<double>::pi * (double) (i - (length - fade)) / (double) fade));
        ir.setSample (0, i, (float) (h[(size_t) i] * w));
    }
    return ir;
}
} // namespace BuiltinCabs
} // namespace ga
