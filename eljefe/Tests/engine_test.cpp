#include "../Source/ElJefeEngine.h"
#include <cstdio>
#include <cmath>
static int failures = 0;
static void check (bool ok, const char* name, double v)
{
    std::printf ("%-48s %s  (%.4f)\n", name, ok ? "OK " : "FAIL", v);
    if (! ok) ++failures;
}
int main()
{
    eljefe::Engine e; e.prepare (48000.0);
    e.setParameters (0, 20, 4, 2, true, 80, 0, 0.5, 0.5);
    check (std::abs (e.attackMs() - 0.6) < 0.01, "attaque rapide 0.6 ms (BA-6)", e.attackMs());
    check (std::abs (e.releaseMs() - 330.0) < 1.0, "release mediane 330 ms", e.releaseMs());

    // GR sur sinus fort : doit compresser franchement sans écraser
    double peak = 0;
    for (int n = 0; n < 96000; ++n)
    {
        const float y = e.processSample (static_cast<float> (
            0.9 * std::sin (2.0*M_PI*200.0*n/48000.0)), 0);
        if (n > 48000) peak = std::max (peak, static_cast<double> (std::abs (y)));
    }
    std::printf ("GR %.1f dB, crete sortie %.3f\n", e.gainReductionDb(), peak);
    check (e.gainReductionDb() > 3.0, "reduction de gain presente", e.gainReductionDb());
    check (peak < 0.9 && peak > 0.1, "crete reduite mais vivante", peak);

    // Signal faible : quasi pas de GR
    eljefe::Engine e2; e2.prepare (48000.0);
    e2.setParameters (0, 20, 4, 2, true, 80, 0, 0.5, 0.5);
    for (int n = 0; n < 48000; ++n)
        e2.processSample (static_cast<float> (
            0.02 * std::sin (2.0*M_PI*200.0*n/48000.0)), 0);
    check (e2.gainReductionDb() < 1.0, "signal faible peu compresse", e2.gainReductionDb());

    // Release dual : traîne plus longue qu'en single
    auto grAfterSilence = [] (bool dual)
    {
        eljefe::Engine eng; eng.prepare (48000.0);
        eng.setParameters (6, 24, 4, 2, dual, 80, 0, 0.5, 0.5);
        for (int n = 0; n < 48000; ++n)
            eng.processSample (static_cast<float> (
                0.9 * std::sin (2.0*M_PI*200.0*n/48000.0)), 0);
        for (int n = 0; n < 24000; ++n) eng.processSample (0.0f, 0);
        return eng.gainReductionDb();
    };
    const double dual = grAfterSilence (true), single = grAfterSilence (false);
    std::printf ("GR apres 0.5 s silence : dual %.2f, single %.2f\n", dual, single);
    check (dual > single, "dual release = traine programme-dependante", dual - single);

    // Sidechain filter : le grave déclenche moins avec filtre haut
    auto grAt = [] (double freq, double scHz)
    {
        eljefe::Engine eng; eng.prepare (48000.0);
        eng.setParameters (0, 20, 4, 2, true, scHz, 0, 0.0, 0.0);
        for (int n = 0; n < 96000; ++n)
            eng.processSample (static_cast<float> (
                0.9 * std::sin (2.0*M_PI*freq*n/48000.0)), 0);
        return eng.gainReductionDb();
    };
    check (grAt (50.0, 250.0) < grAt (50.0, 20.0),
           "filtre sidechain protege du grave", grAt (50.0, 250.0) - grAt (50.0, 20.0));

    std::printf (failures == 0 ? "\nTOUS LES TESTS OK\n" : "\n%d ECHEC(S)\n", failures);
    return failures;
}
