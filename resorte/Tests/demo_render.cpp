#include "../Source/ResorteEngine.h"
#include <cstdio>
#include <cmath>
#include <vector>
#include <cstdint>
#include <algorithm>
// Démo A/B Resorte sur voix réelle : lit un WAV 16 bits mono,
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
    struct Setting { int tank; double decay, predelay, mix; };
    const Setting settings[4] = {
        { 2, 3.0, 50, 0.0 },      // dry
        { 2, 2.5, 50, 0.18 },     // voix
        { 0, 1.2, 20, 0.30 },     // tank A sombre court (body)
        { 1, 5.0, 120, 0.40 }     // tank B clair, throw long
    };
    for (int s = 0; s < 4; ++s)
    {
        resorte::Engine engine; engine.prepare (sr);
        engine.setParameters (settings[s].tank, settings[s].decay,
                              settings[s].predelay, 0, 0, true, 0.2, 0.5);
        std::vector<float> wet (section);
        for (int i = 0; i < section; ++i)
        {
            const float x = dry[s * section + i];
            const float w = engine.processSample (x, 0);
            wet[i] = static_cast<float> (x * (1.0 - settings[s].mix)
                                         + w * settings[s].mix);
        }
        for (int i = 0; i < section; ++i)
            out[s * section + i] = std::clamp (wet[i], -0.98f, 0.98f);
        std::printf ("section %d ok\n", s);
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
