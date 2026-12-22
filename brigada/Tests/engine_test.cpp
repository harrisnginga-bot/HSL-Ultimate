#include "../Source/BrigadaEngine.h"
#include <cstdio>
#include <cmath>
static int failures = 0;
static void check (bool ok, const char* name, double v)
{
    std::printf ("%-46s %s  (%.4f)\n", name, ok ? "OK " : "FAIL", v);
    if (! ok) ++failures;
}
int main()
{
    brigada::Engine e; e.prepare (48000.0);
    e.setParameters (0, 0.0, 0.5, 0.0, 0.5, 0.5);
    check (std::abs (e.lfoRateHz() - 0.42) < 0.01, "chorus rate min 0.42 Hz", e.lfoRateHz());
    e.setParameters (0, 10.0, 0.5, 0.0, 0.5, 0.5);
    check (std::abs (e.lfoRateHz() - 3.08) < 0.02, "chorus rate max 3.08 Hz", e.lfoRateHz());
    e.setParameters (1, 0.0, 0.5, 0.0, 0.5, 0.5);
    check (std::abs (e.lfoRateHz() - 3.1) < 0.02, "vibrato rate min 3.1 Hz", e.lfoRateHz());
    e.setParameters (1, 10.0, 0.5, 0.0, 0.5, 0.5);
    check (std::abs (e.lfoRateHz() - 11.1) < 0.05, "vibrato rate max 11.1 Hz", e.lfoRateHz());

    // Préampli : asymétrie = harmonique paire présente, borné
    e.setParameters (0, 5.0, 0.5, 1.0, 0.5, 0.5);
    check (std::abs (e.preamp (0.5) + e.preamp (-0.5)) > 0.001,
           "preamp asymetrique (paires)", e.preamp (0.5) + e.preamp (-0.5));
    check (std::abs (e.preamp (2.0)) < 1.0, "preamp borne", e.preamp (2.0));

    // Chorus : sortie finie, différente du dry, pas de silence
    e.prepare (48000.0);
    e.setParameters (0, 6.0, 0.5, 0.25, 0.5, 0.5);
    double sumSq = 0, diffSq = 0;
    for (int n = 0; n < 48000; ++n)
    {
        const float x = static_cast<float> (0.6 * std::sin (2.0 * M_PI * 220.0 * n / 48000.0));
        const float y = e.processSample (x, 0);
        if (n > 4800) { sumSq += y * y; diffSq += (y - x) * (y - x); }
    }
    check (sumSq > 0.1, "chorus sortie presente", std::sqrt (sumSq / 43200));
    check (diffSq > 0.001, "chorus modifie le signal", std::sqrt (diffSq / 43200));

    // Wet voilé : 10 kHz atténué vs 500 Hz en vibrato wet seul
    auto levelAt = [] (double freq)
    {
        brigada::Engine eng; eng.prepare (48000.0);
        eng.setParameters (1, 0.0, 1.0, 0.0, 0.0, 0.5);
        double sum = 0; int count = 0;
        for (int n = 0; n < 48000; ++n)
        {
            const float y = eng.processSample (static_cast<float> (
                0.5 * std::sin (2.0 * M_PI * freq * n / 48000.0)), 0);
            if (n > 24000) { sum += y * y; ++count; }
        }
        return std::sqrt (sum / count);
    };
    const double lo = levelAt (500.0), hi = levelAt (10000.0);
    std::printf ("wet 500 Hz %.3f, 10 kHz %.3f\n", lo, hi);
    check (hi < lo * 0.6, "wet voile BBD (aigus attenues)", hi / lo);

    std::printf (failures == 0 ? "\nTOUS LES TESTS OK\n" : "\n%d ECHEC(S)\n", failures);
    return failures;
}
