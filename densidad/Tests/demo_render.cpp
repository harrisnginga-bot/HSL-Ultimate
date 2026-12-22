#include "../Source/DensidadEngine.h"
#include <cstdio>
#include <cmath>
#include <vector>
#include <cstdint>
#include <algorithm>
// Démo A/B Densidad sur voix réelle : lit un WAV 16 bits mono,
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
    struct Setting { double inputDb, effect, curve, symmetry; };
    const Setting settings[4] = {
        { 0.0, 0.0, 0.0, 0.0 },        // dry
        { 6.0, 1.0, 0.0, 0.0 },        // procédure officielle Curve 0
        { 6.0, 1.0, 30.0, 0.0 },       // fatness
        { 6.0, 0.6, 10.0, 0.8 }        // voix + chaleur paires
    };
    for (int s = 0; s < 4; ++s)
    {
        densidad::Engine engine; engine.prepare (sr);
        engine.setParameters (settings[s].curve, settings[s].symmetry, true, true);
        const double inGain = std::pow (10.0, settings[s].inputDb / 20.0);
        double sumDry = 0, sumWet = 0;
        std::vector<float> wet (section);
        for (int i = 0; i < section; ++i)
        {
            const float x = dry[s * section + i];
            const float y = engine.processSample (
                static_cast<float> (x * inGain), 0);
            wet[i] = static_cast<float> (x * (1.0 - settings[s].effect)
                                         + y * settings[s].effect);
            sumDry += x * x; sumWet += wet[i] * wet[i];
        }
        const double comp = s == 0 ? 1.0
            : std::sqrt (sumDry / std::max (sumWet, 1e-12));
        std::printf ("section %d : compensation %.2f dB\n", s,
                     20.0 * std::log10 (comp));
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
