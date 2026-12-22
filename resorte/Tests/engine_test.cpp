#include "../Source/ResorteEngine.h"
#include <cstdio>
#include <cmath>
static int failures = 0;
static void check (bool ok, const char* name, double v)
{
    std::printf ("%-48s %s  (%.4f)\n", name, ok ? "OK " : "FAIL", v);
    if (! ok) ++failures;
}
static double energyWindow (double decay, double startSec, double lenSec)
{
    resorte::Engine e; e.prepare (48000.0);
    e.setParameters (2, decay, 0, 0, 0, false, 0.0, 0.5);
    double sum = 0; int count = 0;
    const int total = static_cast<int> ((startSec + lenSec) * 48000);
    for (int n = 0; n < total; ++n)
    {
        const float y = e.processSample (n == 0 ? 0.9f : 0.0f, 0);
        if (n >= startSec * 48000) { sum += y * y; ++count; }
    }
    return std::sqrt (sum / std::max (1, count));
}
int main()
{
    const double early = energyWindow (3.0, 0.1, 0.4);
    const double late = energyWindow (3.0, 2.5, 0.5);
    const double lateShort = energyWindow (0.5, 2.5, 0.5);
    std::printf ("RMS tot %.5f, tard decay3 %.5f, tard decay0.5 %.5f\n",
                 early, late, lateShort);
    check (early > 0.001, "reverb presente apres impulsion", early);
    check (late > lateShort * 3.0, "decay long tient plus longtemps", late / std::max (lateShort, 1e-9));
    check (late < early, "decroissance reelle", late / early);

    // Freeze : énergie encore là après 4 s
    const double frozen = energyWindow (99.0, 4.0, 0.5);
    check (frozen > late, "freeze tient la queue", frozen / std::max (late, 1e-9));

    // Stabilité : pas d'explosion à decay max
    resorte::Engine e; e.prepare (48000.0);
    e.setParameters (2, 8.0, 50, 8, 4, true, 1.0, 1.0);
    double peak = 0;
    for (int n = 0; n < 480000; ++n)
    {
        const float x = n < 48000
            ? static_cast<float> (0.8 * std::sin (2.0*M_PI*300.0*n/48000.0)) : 0.0f;
        peak = std::max (peak, static_cast<double> (std::abs (e.processSample (x, 0))));
    }
    check (peak < 2.0 && std::isfinite (peak), "stable aux extremes", peak);

    std::printf (failures == 0 ? "\nTOUS LES TESTS OK\n" : "\n%d ECHEC(S)\n", failures);
    return failures;
}
