// Test autonome du moteur DSP (aucun framework requis).
//   g++ -std=c++17 -O2 -I../Source engine_test.cpp -o engine_test && ./engine_test
#include "TapeStopEngine.h"

#include <cmath>
#include <cstdio>
#include <vector>

static int failures = 0;

static void check (bool ok, const char* label)
{
    std::printf ("[%s] %s\n", ok ? "OK  " : "FAIL", label);
    if (! ok) ++failures;
}

int main()
{
    constexpr double sr = 48000.0;
    constexpr double freq = 440.0;

    tapebrake::TapeStopEngine engine;
    engine.prepare (sr, 2);

    tapebrake::Parameters p;
    p.stopTimeSec = 0.8;
    p.startTimeSec = 0.8;
    p.curve = 0.0;
    p.darken = 0.0;          // on mesure le pitch pur
    p.mix = 1.0;

    long long n = 0;
    auto run = [&] (double seconds, std::vector<float>* capture = nullptr)
    {
        const int count = static_cast<int> (seconds * sr);
        double sumSq = 0.0;
        float peak = 0.0f;
        bool finite = true;
        for (int i = 0; i < count; ++i, ++n)
        {
            const float in = static_cast<float> (
                0.8 * std::sin (2.0 * M_PI * freq * static_cast<double> (n) / sr));
            float outL = 0.0f, outR = 0.0f;
            engine.processSample (in, in, outL, outR, p);
            if (! std::isfinite (outL) || ! std::isfinite (outR))
                finite = false;
            sumSq += static_cast<double> (outL) * outL;
            peak = std::max (peak, std::abs (outL));
            if (capture != nullptr)
                capture->push_back (outL);
        }
        struct Result { double rms; float peak; bool finite; };
        return Result { std::sqrt (sumSq / count), peak, finite };
    };

    auto zeroCrossFreq = [&] (const std::vector<float>& x)
    {
        int crossings = 0;
        for (std::size_t i = 1; i < x.size(); ++i)
            if ((x[i - 1] < 0.0f) != (x[i] < 0.0f))
                ++crossings;
        return crossings / 2.0 / (static_cast<double> (x.size()) / sr);
    };

    // 1) Lecture normale : 440 Hz ressort à 440 Hz, niveau conservé.
    std::vector<float> normal;
    auto r1 = run (1.0, &normal);
    // on ignore les 100 premières ms (remplissage du buffer)
    std::vector<float> tail (normal.begin() + 4800, normal.end());
    const double fNormal = zeroCrossFreq (tail);
    std::printf ("normal : f=%.1f Hz rms=%.3f rate=%.3f\n", fNormal, r1.rms,
                 engine.getCurrentRate());
    check (r1.finite && std::abs (fNormal - 440.0) < 5.0, "pitch normal = 440 Hz");
    check (r1.rms > 0.45 && r1.rms < 0.65, "niveau normal conserve");

    // 2) STOP : le pitch s'effondre pendant le freinage...
    p.stopEngaged = true;
    std::vector<float> braking;
    run (0.8, &braking);
    std::vector<float> firstQuarter (braking.begin(), braking.begin() + 9600);
    std::vector<float> lastQuarter (braking.end() - 9600, braking.end());
    const double fEarly = zeroCrossFreq (firstQuarter);
    const double fLate = zeroCrossFreq (lastQuarter);
    std::printf ("freinage : f debut=%.1f Hz, f fin=%.1f Hz, rate=%.4f\n",
                 fEarly, fLate, engine.getCurrentRate());
    check (fEarly > 250.0 && fEarly < 440.0, "pitch baisse des le debut du freinage");
    check (fLate < 80.0, "pitch quasi nul en fin de freinage");

    // 3) ... puis silence complet une fois arrêté (pas de DC, pas de clic figé).
    auto rStopped = run (0.5);
    std::printf ("arrete : rms=%.6f rate=%.4f lag=%.0f samples\n", rStopped.rms,
                 engine.getCurrentRate(), engine.getLagSamples());
    check (engine.isStopped() && engine.getCurrentRate() == 0.0, "etat arrete");
    check (rStopped.rms < 1e-4, "silence complet a l'arret");

    // 4) START + rattrapage : le pitch remonte, dépasse, puis recolle au direct.
    p.stopEngaged = false;
    p.resyncMode = tapebrake::ResyncMode::catchUp;
    std::vector<float> starting;
    auto rStart = run (0.8, &starting);
    std::vector<float> startTail (starting.end() - 9600, starting.end());
    const double fStartTail = zeroCrossFreq (startTail);
    std::printf ("redemarrage : f fin=%.1f Hz rate=%.3f\n", fStartTail,
                 engine.getCurrentRate());
    check (rStart.finite && fStartTail > 300.0, "pitch remonte au redemarrage");

    auto rCatch = run (4.0);
    std::printf ("rattrapage : rate=%.3f lag=%.0f samples (base=%d) rms=%.3f\n",
                 engine.getCurrentRate(), engine.getLagSamples(),
                 tapebrake::TapeStopEngine::kBaseLagSamples, rCatch.rms);
    check (std::abs (engine.getCurrentRate() - 1.0) < 0.01, "retour a vitesse 1x");
    check (std::abs (engine.getLagSamples()
                     - tapebrake::TapeStopEngine::kBaseLagSamples) < sr * 0.05,
           "recolle au direct apres rattrapage");
    check (rCatch.peak < 1.2f, "pas d'explosion de niveau");

    // 5) Mode crossfade : resync propre après un deuxième stop/start.
    p.resyncMode = tapebrake::ResyncMode::crossfade;
    p.stopEngaged = true;
    run (1.2);
    p.stopEngaged = false;
    auto rX = run (2.0);
    std::printf ("crossfade : rate=%.3f lag=%.0f peak=%.3f\n",
                 engine.getCurrentRate(), engine.getLagSamples(), rX.peak);
    check (rX.finite && rX.peak < 1.2f, "crossfade sans clic majeur");
    check (std::abs (engine.getLagSamples()
                     - tapebrake::TapeStopEngine::kBaseLagSamples) < sr * 0.05,
           "crossfade recolle au direct");

    // 6) Vari-speed manuel à 50 % : 440 -> 220 Hz.
    p.speed = 0.5;
    std::vector<float> half;
    run (1.0, &half);
    std::vector<float> halfTail (half.begin() + 24000, half.end());
    const double fHalf = zeroCrossFreq (halfTail);
    std::printf ("vari-speed 50%% : f=%.1f Hz\n", fHalf);
    check (std::abs (fHalf - 220.0) < 8.0, "vari-speed 50% = octave en dessous");

    // 7) Darken activé + freinage long : toujours fini et borné.
    p.speed = 1.0;
    p.darken = 1.0;
    p.stopTimeSec = 3.0;
    engine.requestResync();
    run (0.5);
    p.stopEngaged = true;
    auto rDark = run (3.5);
    check (rDark.finite && rDark.peak < 1.2f, "darken + freinage long bornes");

    // 8) Rampe facon Vari-Fi (curve = -0,67 -> exposant k = 0,5) :
    //    Slow Down : rate(phase) = (1-phase)^0,5 ; la source consommee
    //    pendant la rampe vaut 2/3 de sa duree -- c'est la signature
    //    documentee des modes Fit To / Extend d'Avid Vari-Fi (le rendu
    //    Extend fait 150 % de la selection, Fit To n'en joue que 2/3).
    //    Speed Up : miroir temporel, rate(phase) = phase^0,5.
    {
        tapebrake::TapeStopEngine e2;
        e2.prepare (sr, 2);
        tapebrake::Parameters pv;
        pv.stopTimeSec = 0.9;
        pv.startTimeSec = 0.9;
        pv.curve = -0.67;
        pv.darken = 0.0;
        pv.mix = 1.0;
        long long m = 0;
        auto step = [&] (int count, double* rateOut = nullptr)
        {
            for (int i = 0; i < count; ++i, ++m)
            {
                const float in = static_cast<float> (
                    0.8 * std::sin (2.0 * M_PI * freq * static_cast<double> (m) / sr));
                float oL = 0.0f, oR = 0.0f;
                e2.processSample (in, in, oL, oR, pv);
            }
            if (rateOut != nullptr) *rateOut = e2.getCurrentRate();
        };
        step (static_cast<int> (sr));            // 1 s de lecture normale
        pv.stopEngaged = true;
        double r25 = 0, r50 = 0, r75 = 0;
        step (static_cast<int> (0.25 * 0.9 * sr), &r25);
        step (static_cast<int> (0.25 * 0.9 * sr), &r50);
        step (static_cast<int> (0.25 * 0.9 * sr), &r75);
        step (static_cast<int> (0.25 * 0.9 * sr));
        const double lagStop = e2.getLagSamples();
        const double expectedLag = tapebrake::TapeStopEngine::kBaseLagSamples
                                 + (1.0 - 2.0 / 3.0) * 0.9 * sr;
        std::printf ("varifi slow down : rate .25=%.3f .50=%.3f .75=%.3f "
                     "lag=%.0f (attendu ~%.0f)\n", r25, r50, r75, lagStop, expectedLag);
        check (std::abs (r25 - 0.866) < 0.06, "Vari-Fi: rate(25%) ~ sqrt(0,75)");
        check (std::abs (r50 - 0.707) < 0.06, "Vari-Fi: rate(50%) ~ sqrt(0,50)");
        check (std::abs (r75 - 0.500) < 0.06, "Vari-Fi: rate(75%) ~ sqrt(0,25)");
        check (std::abs (lagStop - expectedLag) < 0.12 * expectedLag,
               "Vari-Fi: source consommee = 2/3 de la rampe (signature Fit To)");
        check (e2.isStopped(), "Vari-Fi: arret complet en fin de rampe");

        pv.stopEngaged = false;
        pv.resyncMode = tapebrake::ResyncMode::stayDelayed; // pas de resync parasite
        double u25 = 0, u50 = 0;
        step (static_cast<int> (0.25 * 0.9 * sr), &u25);
        step (static_cast<int> (0.25 * 0.9 * sr), &u50);
        step (static_cast<int> (0.50 * 0.9 * sr));
        std::printf ("varifi speed up : rate .25=%.3f .50=%.3f fin=%.3f\n",
                     u25, u50, e2.getCurrentRate());
        check (std::abs (u25 - 0.500) < 0.06, "Vari-Fi: speed up rate(25%) ~ sqrt(0,25)");
        check (std::abs (u50 - 0.707) < 0.06, "Vari-Fi: speed up rate(50%) ~ sqrt(0,50)");
        check (std::abs (e2.getCurrentRate() - 1.0) < 0.01,
               "Vari-Fi: speed up revient a 1x");
    }

    std::printf (failures == 0 ? "\nTOUS LES TESTS PASSENT\n"
                               : "\n%d TEST(S) EN ECHEC\n", failures);
    return failures == 0 ? 0 : 1;
}
