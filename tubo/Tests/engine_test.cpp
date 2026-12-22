#include "../Source/TuboEngine.h"
#include <cstdio>
#include <cmath>
static int failures = 0;
static void check (bool ok, const char* name, double v)
{
    std::printf ("%-48s %s  (%.4f)\n", name, ok ? "OK " : "FAIL", v);
    if (! ok) ++failures;
}
static double thdDb (int gainStep, double input, int harm)
{
    tubo::Engine e; e.prepare (48000.0);
    e.setParameters (gainStep, input, 0.7, 0.0, 0.5);
    const int N = 48000; double re=0,im=0,re1=0,im1=0;
    for (int n = 0; n < N; ++n)
    {
        const double x = 0.5 * std::sin (2.0 * M_PI * 1000.0 * n / 48000.0);
        const double y = e.processSample (static_cast<float> (x), 0);
        if (n > 4800)
        {
            re += y * std::cos (2.0*M_PI*1000.0*harm*n/48000.0);
            im -= y * std::sin (2.0*M_PI*1000.0*harm*n/48000.0);
            re1 += y * std::cos (2.0*M_PI*1000.0*n/48000.0);
            im1 -= y * std::sin (2.0*M_PI*1000.0*n/48000.0);
        }
    }
    return 20.0 * std::log10 (std::hypot (re,im) / std::hypot (re1,im1));
}
int main()
{
    tubo::Engine e; e.prepare (48000.0);
    e.setParameters (0, 5.0, 0.7, 0.0, 0.5);
    const double fb40 = e.feedbackAmount();
    e.setParameters (4, 5.0, 0.7, 0.0, 0.5);
    check (fb40 > e.feedbackAmount(), "feedback decroit avec le gain", fb40 - e.feedbackAmount());

    const double h2_40 = thdDb (0, 5.0, 2), h2_60 = thdDb (4, 5.0, 2);
    const double h3_40 = thdDb (0, 5.0, 3), h3_60 = thdDb (4, 5.0, 3);
    std::printf ("H2 40dB %.1f / 60dB %.1f ; H3 40dB %.1f / 60dB %.1f\n",
                 h2_40, h2_60, h3_40, h3_60);
    check (h2_60 > h2_40, "60 dB plus colore que 40 dB (H2)", h2_60 - h2_40);
    check (h2_60 > -60.0 && h2_60 < -15.0, "H2 chaleur presente mais douce", h2_60);
    check (h3_60 < h2_60 + 6.0, "pas de durete impaire dominante", h3_60 - h2_60);

    // Propre a bas niveau, borne a fort niveau
    tubo::Engine e2; e2.prepare (48000.0);
    e2.setParameters (2, 8.0, 0.7, 0.0, 0.5);
    double peak = 0;
    for (int n = 0; n < 48000; ++n)
    {
        const float y = e2.processSample (static_cast<float> (
            0.95 * std::sin (2.0*M_PI*200.0*n/48000.0)), 0);
        if (n > 4800) peak = std::max (peak, static_cast<double> (std::abs (y)));
    }
    check (peak < 1.2 && peak > 0.3, "sortie bornee, headroom", peak);

    // Low cut attenue le grave
    auto levelAt = [] (double freq, double cut)
    {
        tubo::Engine eng; eng.prepare (48000.0);
        eng.setParameters (2, 5.0, 0.7, cut, 0.5);
        double sum=0; int c=0;
        for (int n = 0; n < 48000; ++n)
        {
            const float y = eng.processSample (static_cast<float> (
                0.4 * std::sin (2.0*M_PI*freq*n/48000.0)), 0);
            if (n > 24000) { sum += y*y; ++c; }
        }
        return std::sqrt (sum/c);
    };
    const double noCut = levelAt (40.0, 0.0), cut = levelAt (40.0, 120.0);
    check (cut < noCut * 0.75, "low cut 120 Hz attenue 40 Hz", cut/noCut);

    std::printf (failures == 0 ? "\nTOUS LES TESTS OK\n" : "\n%d ECHEC(S)\n", failures);
    return failures;
}
