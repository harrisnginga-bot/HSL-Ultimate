#include "../Source/ElJefeEngine.h"
#include <cstdio>
#include <cmath>
#include <vector>
#include <cstdint>
#include <algorithm>
// Démo A/B El Jefe sur voix réelle : lit un WAV 16 bits mono,
// sections dry / Curve 0 / Curve +30 / Symmetry chaleur, RMS compensé.
int main (int argc, char** argv)
{
    if (argc < 3) { std::printf ("usage: demo voix.wav sortie.wav\n"); return 1; }
    FILE* f = std::fopen (argv[1], "rb");
    if (! f) { std::printf ("voix introuvable\n"); return 1; }
    std::fseek (f, 0, SEEK_END); long size = std::ftell (f); std::fseek (f, 44, SEEK_SET);
    const int total = static_cast<int> ((size - 44) / 2);
    std::vector<float> dry (total);
    for (int i = 0; i < total; ++i)
    {
        int16_t v; std::fread (&v, 2, 1, f); dry[i] = v / 32768.0f;
    }
    std::fclose (f);
    const int sr = 48000;
    const int section = total / 4;
    std::vector<float> out (total);
    struct Setting { double input, thr; int atk, rel; double sc, makeup; };
    const Setting settings[4] = {
        { 0, 0, 3, 2, 80, 0 },        // dry (threshold 0)
        { 8, 18, 2, 2, 80, 0.5 },     // touche finale ~1 dB
        { 6, 26, 3, 1, 80, 4.0 },     // voix slam
        { 10, 32, 4, 2, 80, 6.0 }     // extrême
    };
    for (int s = 0; s < 4; ++s)
    {
        eljefe::Engine engine; engine.prepare (sr);
        engine.setParameters (settings[s].input, settings[s].thr,
                              settings[s].atk, settings[s].rel, true,
                              settings[s].sc, settings[s].makeup, 0.5, 0.5);
        double sumDry = 0, sumWet = 0;
        std::vector<float> wet (section);
        for (int i = 0; i < section; ++i)
        {
            const float x = dry[s * section + i];
            wet[i] = s == 0 ? x : engine.processSample (x, 0);
            sumDry += x * x; sumWet += wet[i] * wet[i];
        }
        const double comp = s == 0 ? 1.0
            : std::sqrt (sumDry / std::max (sumWet, 1e-12));
        std::printf ("section %d : GR %.1f dB, compensation %.2f dB\n", s,
                     engine.gainReductionDb(), 20.0 * std::log10 (comp));
        for (int i = 0; i < section; ++i)
            out[s * section + i] = std::clamp (
                static_cast<float> (wet[i] * comp), -0.98f, 0.98f);
    }
    FILE* o = std::fopen (argv[2], "wb");
    auto u32 = [&] (uint32_t v) { std::fwrite (&v, 4, 1, o); };
    auto u16 = [&] (uint16_t v) { std::fwrite (&v, 2, 1, o); };
    const uint32_t dataBytes = static_cast<uint32_t> (total) * 2;
    std::fwrite ("RIFF", 1, 4, o); u32 (36 + dataBytes);
    std::fwrite ("WAVEfmt ", 1, 8, o); u32 (16); u16 (1); u16 (1);
    u32 (sr); u32 (sr * 2); u16 (2); u16 (16);
    std::fwrite ("data", 1, 4, o); u32 (dataBytes);
    for (float s : out)
    {
        const int16_t v = static_cast<int16_t> (s * 32767.0f);
        std::fwrite (&v, 2, 1, o);
    }
    std::fclose (o);
    std::printf ("demo ecrite : %s\n", argv[2]);
    return 0;
}
