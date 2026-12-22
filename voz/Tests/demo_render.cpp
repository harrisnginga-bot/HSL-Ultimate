#include "../Source/VozEngine.h"
#include <cstdio>
#include <cmath>
#include <vector>
#include <cstdint>

// Démo A/B VOZ : kick + 808 + voix synthétisée (formants), sections
// dry / preset kick / amplitude max, pour comparaison à l'oreille.
static void writeWav (const char* path, const std::vector<float>& L,
                      const std::vector<float>& R, int sr)
{
    FILE* f = std::fopen (path, "wb");
    auto u32 = [&] (uint32_t v) { std::fwrite (&v, 4, 1, f); };
    auto u16 = [&] (uint16_t v) { std::fwrite (&v, 2, 1, f); };
    const uint32_t dataBytes = static_cast<uint32_t> (L.size()) * 4;
    std::fwrite ("RIFF", 1, 4, f); u32 (36 + dataBytes);
    std::fwrite ("WAVEfmt ", 1, 8, f); u32 (16); u16 (1); u16 (2);
    u32 (sr); u32 (sr * 4); u16 (4); u16 (16);
    std::fwrite ("data", 1, 4, f); u32 (dataBytes);
    for (size_t i = 0; i < L.size(); ++i)
    {
        for (float s : { L[i], R[i] })
        {
            const int16_t v = static_cast<int16_t> (
                std::clamp (s, -1.0f, 1.0f) * 32767.0f);
            std::fwrite (&v, 2, 1, f);
        }
    }
    std::fclose (f);
}

int main (int argc, char** argv)
{
    const int sr = 48000;
    const double bpm = 92.0, beat = 60.0 / bpm;
    const double totalSec = beat * 16.0;  // 4 mesures
    const int total = static_cast<int> (sr * totalSec);
    std::vector<float> dry (total, 0.0f), outL (total), outR (total);

    // Source : kick sur les temps, 808 en syncope, voix formants en phrase
    for (int n = 0; n < total; ++n)
    {
        const double t = n / static_cast<double> (sr);
        double x = 0.0;
        const double tb = std::fmod (t, beat);
        // Kick : pitch drop 120 -> 45 Hz
        const double kf = 45.0 + 75.0 * std::exp (-tb * 30.0);
        x += 0.85 * std::sin (2.0 * M_PI * kf * tb) * std::exp (-tb * 9.0);
        // 808 : fondamentale 41 Hz (mi1) + harmonique, tenue
        const double t808 = std::fmod (t + beat * 0.5, beat * 2.0);
        x += 0.35 * std::sin (2.0 * M_PI * 41.2 * t) * std::exp (-t808 * 1.2);
        x += 0.10 * std::sin (2.0 * M_PI * 82.4 * t) * std::exp (-t808 * 1.6);
        // Voix synthétisée : fondamentale 110 Hz + formants, vibrato léger
        const double vib = 1.0 + 0.006 * std::sin (2.0 * M_PI * 5.0 * t);
        const double f0 = 110.0 * vib;
        const double env = 0.5 + 0.5 * std::sin (2.0 * M_PI * t / (beat * 4.0));
        double voice = 0.0;
        const double formants[] = { 110.0, 220.0, 730.0, 1090.0, 2440.0 };
        const double amps[] = { 0.30, 0.18, 0.12, 0.07, 0.03 };
        for (int i = 0; i < 5; ++i)
            voice += amps[i] * std::sin (2.0 * M_PI * formants[i] * (i < 2 ? vib : 1.0) * t
                                         + (i == 0 ? 0.0 : 0.3 * i));
        (void) f0;
        x += voice * env * 0.7;
        dry[n] = static_cast<float> (x * 0.55);
    }

    voz::Engine engine;
    engine.prepare (sr);
    for (int n = 0; n < total; ++n)
    {
        const double t = n / static_cast<double> (sr);
        const int bar = static_cast<int> (t / (beat * 4.0));
        float y;
        if (bar == 0)
        {
            engine.setParameters (0.0, 5.0, 0, false);       // dry (plat)
            y = engine.processSample (dry[n], 0);
            engine.processSample (dry[n], 1);
        }
        else if (bar == 1)
        {
            engine.setParameters (3.0, 8.0, 1, false);       // preset kick
            y = engine.processSample (dry[n], 0);
            engine.processSample (dry[n], 1);
        }
        else if (bar == 2)
        {
            engine.setParameters (6.0, 5.0, 2, false);       // voix 100 Hz
            y = engine.processSample (dry[n], 0);
            engine.processSample (dry[n], 1);
        }
        else
        {
            engine.setParameters (10.0, 7.0, 1, false);      // max, relais
            y = engine.processSample (dry[n], 0) * 0.45f;    // compensé
            engine.processSample (dry[n], 1);
        }
        outL[n] = outR[n] = std::clamp (y, -0.98f, 0.98f);
    }

    const char* path = argc > 1 ? argv[1] : "VOZ-demo-AB.wav";
    writeWav (path, outL, outR, sr);
    std::printf ("demo ecrite : %s (%.1f s)\n", path, totalSec);
    return 0;
}
