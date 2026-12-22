#include "../Source/DensidadEngine.h"
#include <cstdio>
#include <cmath>
#include <vector>
static int failures = 0;
static void check (bool ok, const char* name, double v)
{
    std::printf ("%-48s %s  (%.4f)\n", name, ok ? "OK " : "FAIL", v);
    if (! ok) ++failures;
}
int main()
{
    for (double curve : { -50.0, 0.0, 30.0, 50.0 })
    {
        auto k = densidad::coeffsForCurve (curve);
        check (std::abs (densidad::shape (1.0, k) - 1.0) < 1e-9,
               "f(1)=1 plafond fixe", densidad::shape (1.0, k));
        check (std::abs (densidad::shape (0.0, k)) < 1e-12, "f(0)=0", 0.0);
    }
    auto k50 = densidad::coeffsForCurve (50.0);
    check (std::abs (densidad::shape (0.5, k50) - 0.75) < 1e-9,
           "Curve +50 : parabole 2x-x2", densidad::shape (0.5, k50));
    auto k0 = densidad::coeffsForCurve (0.0);
    const double slope0 = densidad::shape (0.001, k0) / 0.001;
    check (std::abs (slope0 - 1.5) < 0.01, "pente origine Curve 0 = 1.5", slope0);

    // Harmoniques : sinus 1 kHz, mesure DFT des harmoniques 2 et 3
    auto harmonicDb = [] (bool antiAlias, double symmetry, int harm)
    {
        densidad::Engine e; e.prepare (48000.0);
        e.setParameters (30.0, symmetry, true, antiAlias);
        const int N = 48000; double re = 0, im = 0, re1 = 0, im1 = 0;
        for (int n = 0; n < N; ++n)
        {
            const double x = 0.9 * std::sin (2.0 * M_PI * 1000.0 * n / 48000.0);
            const double y = e.processSample (static_cast<float> (x), 0);
            if (n > 4800)
            {
                re += y * std::cos (2.0 * M_PI * 1000.0 * harm * n / 48000.0);
                im -= y * std::sin (2.0 * M_PI * 1000.0 * harm * n / 48000.0);
                re1 += y * std::cos (2.0 * M_PI * 1000.0 * n / 48000.0);
                im1 -= y * std::sin (2.0 * M_PI * 1000.0 * n / 48000.0);
            }
        }
        return 20.0 * std::log10 (std::hypot (re, im) / std::hypot (re1, im1));
    };
    const double h2 = harmonicDb (false, 0.0, 2);
    const double h3 = harmonicDb (false, 0.0, 3);
    const double h2sym = harmonicDb (false, 1.0, 2);
    std::printf ("H2 %.1f dB, H3 %.1f dB, H2 symmetry %.1f dB\n", h2, h3, h2sym);
    check (h2 < -60.0, "harmoniques impaires seulement (H2 bas)", h2);
    check (h3 > -40.0 && h3 < -5.0, "H3 presente", h3);
    check (h2sym > h2 + 20.0, "Symmetry ajoute les paires (chaleur)", h2sym);

    // Aliasing : sinus 12 kHz drive fort, energie hors harmoniques
    auto aliasDb = [] (bool antiAlias)
    {
        densidad::Engine e; e.prepare (48000.0);
        e.setParameters (50.0, 0.0, true, antiAlias);
        const int N = 48000;
        std::vector<double> y (N);
        for (int n = 0; n < N; ++n)
            y[n] = e.processSample (static_cast<float> (
                0.95 * std::sin (2.0 * M_PI * 10000.0 * n / 48000.0)), 0);
        // DFT grossiere sur bins non harmoniques (12k harmoniques: 12k,36k->12k replie)
        double worst = -200.0;
        for (int bin = 100; bin < 24000; bin += 100)
        {
            if (bin % 10000 == 0) continue;
            double re = 0, im = 0;
            for (int n = 4800; n < N; ++n)
            {
                re += y[n] * std::cos (2.0 * M_PI * bin * n / 48000.0);
                im -= y[n] * std::sin (2.0 * M_PI * bin * n / 48000.0);
            }
            worst = std::max (worst, 20.0 * std::log10 (std::hypot (re, im) / (N - 4800) * 2.0 + 1e-12));
        }
        return worst;
    };
    const double aliasNaive = aliasDb (false);
    const double aliasAdaa = aliasDb (true);
    std::printf ("aliasing pire bin : naif %.1f dBFS, ADAA %.1f dBFS\n", aliasNaive, aliasAdaa);
    check (aliasAdaa < aliasNaive, "ADAA reduit l'aliasing vs original", aliasAdaa - aliasNaive);

    std::printf (failures == 0 ? "\nTOUS LES TESTS OK\n" : "\n%d ECHEC(S)\n", failures);
    return failures;
}
