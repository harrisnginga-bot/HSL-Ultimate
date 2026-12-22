#include "../Source/VozEngine.h"
#include <cstdio>
#include <cmath>

static int failures = 0;
static void check (bool ok, const char* name, double value)
{
    std::printf ("%-46s %s  (%.2f)\n", name, ok ? "OK " : "FAIL", value);
    if (! ok) ++failures;
}

// Gain en dB mesuré par sinus entretenu, après stabilisation.
static double measureDb (voz::Engine& e, double freq, double sr = 48000.0)
{
    const int total = static_cast<int> (sr * 2.0);
    double inSq = 0.0, outSq = 0.0;
    int counted = 0;
    for (int n = 0; n < total; ++n)
    {
        const double x = 0.25 * std::sin (2.0 * 3.141592653589793 * freq * n / sr);
        const double y = e.processSample (static_cast<float> (x), 0);
        if (n > total / 2)
        {
            inSq += x * x;
            outSq += y * y;
            ++counted;
        }
    }
    return 10.0 * std::log10 ((outSq / counted) / (inSq / counted));
}

int main()
{
    // Correspondances knob / centre (manuel UA)
    check (std::abs (voz::knobToHz (5.0, 0) - 40.0) < 0.01, "centre 40 a knob 5", voz::knobToHz (5.0, 0));
    check (std::abs (voz::knobToHz (0.0, 0) - 60.0) < 0.01, "knob 0 = 60 Hz (inverse)", voz::knobToHz (0.0, 0));
    check (std::abs (voz::knobToHz (10.0, 0) - 18.0) < 0.01, "knob 10 = 18 Hz", voz::knobToHz (10.0, 0));
    check (std::abs (voz::knobToHz (5.0, 3) - 200.0) < 0.01, "centre 200 a knob 5", voz::knobToHz (5.0, 3));
    check (std::abs (voz::amplitudeToDb (10.0) - 18.8) < 0.01, "amplitude 10 = +18.8 dB", voz::amplitudeToDb (10.0));
    check (voz::amplitudeToDb (5.0) < 6.0, "course log: amp 5 < 6 dB", voz::amplitudeToDb (5.0));

    // Réponse mesurée : centre 100, knob 5 (100 Hz), amplitude max
    {
        voz::Engine e;
        e.prepare (48000.0);
        e.setParameters (10.0, 5.0, 2, false);
        const double at100 = measureDb (e, 100.0);
        const double at50 = measureDb (e, 50.0);
        const double at25 = measureDb (e, 25.0);
        const double at1000 = measureDb (e, 1000.0);
        std::printf ("amp10 @100Hz: pic %.1f dB, 50Hz %.1f, 25Hz %.1f, 1kHz %.2f\n",
                     at100, at50, at25, at1000);
        check (at100 > 15.0 && at100 < 20.0, "pic ~+18 dB a 100 Hz", at100);
        check (at50 < -12.0, "pente forte sous le pic (50 Hz)", at50);
        check (at25 < at50 - 15.0, "~-24 dB/oct sous le pic", at25 - at50);
        check (std::abs (at1000) < 0.2, "plat au-dessus (1 kHz)", at1000);
    }

    // Amplitude 0 = plat ; Flat = plat même à amplitude max
    {
        voz::Engine e;
        e.prepare (48000.0);
        e.setParameters (0.0, 5.0, 2, false);
        check (std::abs (measureDb (e, 100.0)) < 0.2, "amplitude 0 = plat", measureDb (e, 100.0));
        e.setParameters (10.0, 5.0, 2, true);
        check (std::abs (measureDb (e, 100.0)) < 0.2, "Flat = plat", measureDb (e, 100.0));
    }

    // Amplitude moyenne : pic modéré, pente toujours là
    {
        voz::Engine e;
        e.prepare (48000.0);
        e.setParameters (6.0, 5.0, 0, false);  // 40 Hz
        const double at40 = measureDb (e, 40.0);
        const double at20 = measureDb (e, 20.0);
        std::printf ("amp6 @40Hz: pic %.1f dB, 20Hz %.1f\n", at40, at20);
        check (at40 > 4.0 && at40 < 10.0, "pic modere a amp 6", at40);
        check (at20 < -10.0, "nettoyage sous 40 Hz", at20);
    }

    std::printf (failures == 0 ? "\nTOUS LES TESTS OK\n" : "\n%d ECHEC(S)\n", failures);
    return failures;
}
