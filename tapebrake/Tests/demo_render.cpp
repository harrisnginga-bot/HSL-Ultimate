// Génère TapeBrake-demo.wav : une boucle synthétisée (accords + batterie)
// traitée par le moteur Tape Brake.
//   g++ -std=c++17 -O2 -I../Source demo_render.cpp -o demo_render
//   ./demo_render TapeBrake-demo.wav
//
// Scénario : 2 mesures normales, freinage 0,8 s jusqu'au silence pile sur
// la mesure 3, 1 temps d'arrêt, redémarrage 0,8 s avec crossfade direct.
#include "TapeStopEngine.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <vector>

namespace
{
constexpr double kSr = 48000.0;
constexpr double kBpm = 92.0;
constexpr double kBeat = 60.0 / kBpm;
constexpr double kBar = kBeat * 4.0;
constexpr double kDuration = 10.5;

uint32_t noiseState = 22222;
float noise()
{
    noiseState = noiseState * 1664525u + 1013904223u;
    return static_cast<float> ((noiseState >> 9) & 0x7FFFFF) / 4194304.0f - 1.0f;
}

double sawish (double phase)   // scie adoucie (3 harmoniques)
{
    return std::sin (phase) + 0.5 * std::sin (2.0 * phase)
         + 0.25 * std::sin (3.0 * phase);
}

void writeWav (const char* path, const std::vector<float>& interleaved)
{
    std::ofstream f (path, std::ios::binary);
    const uint32_t dataBytes = static_cast<uint32_t> (interleaved.size() * 2);
    auto u32 = [&] (uint32_t v) { f.write (reinterpret_cast<char*> (&v), 4); };
    auto u16 = [&] (uint16_t v) { f.write (reinterpret_cast<char*> (&v), 2); };
    f.write ("RIFF", 4); u32 (36 + dataBytes); f.write ("WAVEfmt ", 8);
    u32 (16); u16 (1); u16 (2); u32 (static_cast<uint32_t> (kSr));
    u32 (static_cast<uint32_t> (kSr) * 4); u16 (4); u16 (16);
    f.write ("data", 4); u32 (dataBytes);
    for (float s : interleaved)
    {
        const int16_t v = static_cast<int16_t> (
            std::clamp (s, -1.0f, 1.0f) * 32767.0f);
        f.write (reinterpret_cast<const char*> (&v), 2);
    }
}
} // namespace

int main (int argc, char** argv)
{
    const char* outPath = argc > 1 ? argv[1] : "TapeBrake-demo.wav";

    // Am - F - C - G (basse, puis accord)
    const double chords[4][4] = {
        { 55.00, 220.00, 261.63, 329.63 },   // Am
        { 43.65, 174.61, 220.00, 261.63 },   // F
        { 65.41, 261.63, 329.63, 392.00 },   // C
        { 49.00, 196.00, 246.94, 293.66 },   // G
    };

    tapebrake::TapeStopEngine engine;
    engine.prepare (kSr, 2);
    tapebrake::Parameters p;
    p.stopTimeSec = 0.8;
    p.startTimeSec = 0.8;
    p.curve = 0.3;
    p.darken = 0.6;
    p.resyncMode = tapebrake::ResyncMode::crossfade;

    const double stopAt = 2.0 * kBar - 0.8;        // silence sur la mesure 3
    const double startAt = 2.0 * kBar + kBeat;     // 1 temps d'arrêt

    std::vector<float> out;
    out.reserve (static_cast<std::size_t> (kDuration * kSr * 2));

    double padPhase[3] = { 0, 0, 0 };
    double bassPhase = 0.0;
    float hatLp = 0.0f;

    const int total = static_cast<int> (kDuration * kSr);
    for (int n = 0; n < total; ++n)
    {
        const double t = n / kSr;
        const int bar = static_cast<int> (t / kBar) % 4;
        const double beatPos = std::fmod (t, kBeat) / kBeat;
        const double barPos = std::fmod (t, kBar) / kBar;
        const int beatInBar = static_cast<int> (std::fmod (t, kBar) / kBeat);

        // Nappe d'accords
        double pad = 0.0;
        const double padEnv = std::min (1.0, barPos * 8.0)
                            * (1.0 - 0.25 * barPos);
        for (int v = 0; v < 3; ++v)
        {
            padPhase[v] += 2.0 * M_PI * chords[bar][v + 1] / kSr;
            pad += sawish (padPhase[v]);
        }
        pad *= 0.055 * padEnv;

        // Basse sur les temps
        bassPhase += 2.0 * M_PI * chords[bar][0] * 2.0 / kSr;
        const double bass = std::sin (bassPhase) * 0.30
                          * std::exp (-beatPos * 3.0);

        // Kick temps 1 et 3 (+ syncope), caisse claire 2 et 4, charley croches
        double kick = 0.0;
        if (beatInBar == 0 || beatInBar == 2)
        {
            const double kt = beatPos * kBeat;
            kick = std::sin (2.0 * M_PI * (120.0 * std::exp (-kt * 30.0) + 45.0) * kt)
                 * 0.85 * std::exp (-kt * 14.0);
        }
        double snare = 0.0;
        if (beatInBar == 1 || beatInBar == 3)
            snare = noise() * 0.28 * std::exp (-beatPos * kBeat * 28.0);

        const double eighth = std::fmod (t, kBeat / 2.0) / (kBeat / 2.0);
        const float hatRaw = noise();
        hatLp += 0.08f * (hatRaw - hatLp);
        const double hat = (hatRaw - hatLp) * 0.16 * std::exp (-eighth * 6.0);

        double dry = pad + bass + kick + snare + hat;
        dry = std::tanh (dry * 1.15) * 0.9;

        p.stopEngaged = (t >= stopAt && t < startAt);
        float outL = 0.0f, outR = 0.0f;
        engine.processSample (static_cast<float> (dry),
                              static_cast<float> (dry * 0.98),
                              outL, outR, p);
        out.push_back (outL);
        out.push_back (outR);
    }

    writeWav (outPath, out);
    std::printf ("Demo ecrite : %s (%.1f s, stop a %.2f s, start a %.2f s)\n",
                 outPath, kDuration, stopAt, startAt);
    return 0;
}
