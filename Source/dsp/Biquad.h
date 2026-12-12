#pragma once

#include <cmath>

namespace ga
{
/** Biquad in double (Transposed Direct Form II), Formeln nach dem RBJ-Audio-EQ-Cookbook.
    double, damit tiefe Frequenzen auch bei 4-fach Oversampling sauber bleiben. */
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    double z1 = 0, z2 = 0;

    void reset() noexcept { z1 = z2 = 0; }

    inline double process (double x) noexcept
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

    void setIdentity() noexcept { b0 = 1; b1 = b2 = a1 = a2 = 0; }

    void lowPass (double sr, double f, double q) noexcept
    {
        const auto w = omega (sr, f);
        const double c = std::cos (w), al = std::sin (w) / (2 * q);
        set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al);
    }

    void highPass (double sr, double f, double q) noexcept
    {
        const auto w = omega (sr, f);
        const double c = std::cos (w), al = std::sin (w) / (2 * q);
        set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
    }

    void peak (double sr, double f, double q, double db) noexcept
    {
        const auto w = omega (sr, f);
        const double c = std::cos (w), al = std::sin (w) / (2 * q), A = std::pow (10.0, db / 40.0);
        set (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }

    void lowShelf (double sr, double f, double db, double q = 0.707) noexcept
    {
        const auto w = omega (sr, f);
        const double c = std::cos (w), al = std::sin (w) / (2 * q), A = std::pow (10.0, db / 40.0), s = 2 * std::sqrt (A) * al;
        set (A * ((A + 1) - (A - 1) * c + s), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - s),
             (A + 1) + (A - 1) * c + s, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - s);
    }

    void highShelf (double sr, double f, double db, double q = 0.707) noexcept
    {
        const auto w = omega (sr, f);
        const double c = std::cos (w), al = std::sin (w) / (2 * q), A = std::pow (10.0, db / 40.0), s = 2 * std::sqrt (A) * al;
        set (A * ((A + 1) + (A - 1) * c + s), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - s),
             (A + 1) - (A - 1) * c + s, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - s);
    }

private:
    static double omega (double sr, double f) noexcept
    {
        const double nyq = sr * 0.49;
        return 2.0 * 3.14159265358979323846 * (f < nyq ? f : nyq) / sr;
    }

    void set (double B0, double B1, double B2, double A0, double A1, double A2) noexcept
    {
        b0 = B0 / A0;
        b1 = B1 / A0;
        b2 = B2 / A0;
        a1 = A1 / A0;
        a2 = A2 / A0;
    }
};

/** Einpoliger Tief-/Hochpass (6 dB/Oktave), z. B. fuer Koppel- und Miller-Kondensatoren. */
struct OnePole
{
    double a = 0, z = 0;

    void setFrequency (double sr, double f) noexcept { a = std::exp (-2.0 * 3.14159265358979323846 * f / sr); }
    void reset() noexcept { z = 0; }
    inline double lowPass (double x) noexcept { return z = x + a * (z - x); }
    inline double highPass (double x) noexcept { return x - lowPass (x); }
};
} // namespace ga
