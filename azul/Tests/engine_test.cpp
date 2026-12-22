#include "../Source/AzulEngine.h"
#include <cstdio>
#include <cmath>
static int failures = 0;
static void check (bool ok, const char* name, double v)
{
    std::printf ("%-50s %s  (%.4f)\n", name, ok ? "OK " : "FAIL", v);
    if (! ok) ++failures;
}
int main()
{
    azul::Engine e; e.prepare (48000.0);
    e.setParameters (-20, 4, 0, 10, 300, 0, 80, 0.5);
    check (std::abs (e.effectiveAttackMs() - 1.0) < 0.01, "Fixed attack 1 ms", e.effectiveAttackMs());
    check (std::abs (e.effectiveReleaseMs() - 50.0) < 0.1, "Fixed release 50 ms", e.effectiveReleaseMs());
    e.setParameters (-20, 4, 2, 120, 800, 0, 80, 0.5);
    check (std::abs (e.effectiveAttackMs() - 1.0) < 0.01, "Fix/Man attack fixe rapide", e.effectiveAttackMs());
    check (std::abs (e.effectiveReleaseMs() - 800.0) < 1.0, "Fix/Man release manuel", e.effectiveReleaseMs());

    // Voix type : GR naturel 3-8 dB à réglages voix
    azul::Engine v; v.prepare (48000.0);
    v.setParameters (-18, 4, 2, 60, 500, 3, 80, 0.5);
    double peak = 0;
    for (int n = 0; n < 96000; ++n)
    {
        const double env = 0.6 + 0.4 * std::sin (2.0*M_PI*2.0*n/48000.0);
        const float y = v.processSample (static_cast<float> (
            0.8 * env * std::sin (2.0*M_PI*180.0*n/48000.0)), 0);
        if (n > 48000) peak = std::max (peak, static_cast<double> (std::abs (y)));
    }
    std::printf ("GR voix %.1f dB, crete %.3f\n", v.gainReductionDb(), peak);
    check (v.gainReductionDb() > 1.5, "GR voix presente", v.gainReductionDb());
    check (peak < 1.1 && peak > 0.15, "crete vivante, pas ecrasee", peak);

    // Mémoire optique : après passage fort, release plus lente
    auto grAfter = [] (bool loudHistory)
    {
        azul::Engine eng; eng.prepare (48000.0);
        eng.setParameters (-18, 4, 1, 5, 300, 0, 80, 0.0);
        const double amp = loudHistory ? 0.95 : 0.3;
        for (int n = 0; n < 144000; ++n)
            eng.processSample (static_cast<float> (
                amp * std::sin (2.0*M_PI*180.0*n/48000.0)), 0);
        for (int n = 0; n < 14400; ++n) eng.processSample (0.0f, 0);
        return eng.gainReductionDb();
    };
    const double loud = grAfter (true), quiet = grAfter (false);
    std::printf ("GR apres silence : historique fort %.2f, faible %.2f\n", loud, quiet);
    check (loud > quiet, "memoire cellule : release programme-dependante", loud - quiet);

    // Ratio plus haut = plus de GR
    auto grRatio = [] (double ratio)
    {
        azul::Engine eng; eng.prepare (48000.0);
        eng.setParameters (-18, ratio, 1, 5, 300, 0, 80, 0.0);
        for (int n = 0; n < 96000; ++n)
            eng.processSample (static_cast<float> (
                0.8 * std::sin (2.0*M_PI*180.0*n/48000.0)), 0);
        return eng.gainReductionDb();
    };
    check (grRatio (10.0) > grRatio (2.0), "ratio 10:1 > 2:1 en GR", grRatio (10.0) - grRatio (2.0));

    std::printf (failures == 0 ? "\nTOUS LES TESTS OK\n" : "\n%d ECHEC(S)\n", failures);
    return failures;
}
