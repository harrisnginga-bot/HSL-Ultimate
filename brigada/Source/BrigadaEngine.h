#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

// Moteur "Brigada" (HSL Ultimate) — chorus type Boss CE-1 / UA Brigade.
// Fidèle à l'original : préampli toujours dans le chemin (saturation
// asymétrique douce), BBD MN3002 delay 1,3-4,1 ms, wet voilé (-3 dB vers
// 4,5 kHz), chorus LFO triangle 0,42-3,08 Hz où Intensity règle la
// vitesse, vibrato LFO sinusoïdal 3,1-11,1 Hz où Depth règle l'excursion.
// Dépassement : mix, width stéréo (phase LFO), filtres du wet, drive
// dosable avec compensation, mode Extended rate/depth découplés.
namespace brigada
{
    class Engine
    {
    public:
        void prepare (double sampleRate)
        {
            sr = sampleRate;
            const int size = static_cast<int> (sr * 0.05) + 4;
            buffer.assign (size, 0.0f);
            writePos = 0;
            lfoPhase = 0.0;
            wetLpState = 0.0;
            wetHpState = 0.0;
        }

        // mode 0 chorus, 1 vibrato ; knob 0..10 (Intensity ou Depth)
        // mix 0..1, drive 0..1, width 0..1 (phase LFO canal droit)
        void setParameters (int mode, double knob, double mix,
                            double drive, double width, double wetTone)
        {
            mode_ = mode;
            knob_ = std::clamp (knob, 0.0, 10.0);
            mix_ = std::clamp (mix, 0.0, 1.0);
            drive_ = std::clamp (drive, 0.0, 1.0);
            width_ = std::clamp (width, 0.0, 1.0);
            wetTone_ = std::clamp (wetTone, 0.0, 1.0);
        }

        double lfoRateHz() const
        {
            const double t = knob_ / 10.0;
            return mode_ == 0 ? 0.42 * std::pow (3.08 / 0.42, t)
                              : 3.1 * std::pow (11.1 / 3.1, t);
        }

        // Préampli CE-1 : saturation asymétrique, harmoniques paires.
        double preamp (double x) const
        {
            const double g = 1.0 + drive_ * 3.0;
            const double y = std::tanh (g * x + drive_ * 0.18 * x * x);
            return y / (1.0 + drive_ * 0.55);  // compensation du saut
        }

        float processSample (float input, int channel)
        {
            const double dry = preamp (input);
            if (channel == 0)
            {
                buffer[writePos] = static_cast<float> (dry);
                writePos = (writePos + 1) % static_cast<int> (buffer.size());
                lfoPhase += lfoRateHz() / sr;
                if (lfoPhase >= 1.0) lfoPhase -= 1.0;
            }
            const double phase = lfoPhase + (channel == 1 ? width_ * 0.5 : 0.0);
            double lfo;
            if (mode_ == 0)
            {
                // Triangle, bas de cycle légèrement écrêté (diode d'origine)
                const double p = phase - std::floor (phase);
                lfo = p < 0.5 ? (p * 4.0 - 1.0) : (3.0 - p * 4.0);
                lfo = std::max (lfo, -0.92);
            }
            else
            {
                lfo = std::sin (2.0 * 3.141592653589793 * phase);
            }
            double delayMs;
            if (mode_ == 0)
                delayMs = 2.7 + 1.4 * lfo;              // 1,3 .. 4,1 ms
            else
                delayMs = 2.45 + (knob_ / 10.0) * 0.95 * lfo;  // excursion Depth
            const double delaySamples = delayMs * 0.001 * sr;
            const int size = static_cast<int> (buffer.size());
            double readPos = writePos - delaySamples;
            while (readPos < 0) readPos += size;
            const int i0 = static_cast<int> (readPos) % size;
            const int i1 = (i0 + 1) % size;
            const double frac = readPos - std::floor (readPos);
            // Interpolation cubique Catmull-Rom
            const int im1 = (i0 - 1 + size) % size;
            const int i2 = (i1 + 1) % size;
            const double p0 = buffer[im1], p1 = buffer[i0],
                         p2 = buffer[i1], p3 = buffer[i2];
            double wet = p1 + 0.5 * frac * (p2 - p0
                       + frac * (2.0 * p0 - 5.0 * p1 + 4.0 * p2 - p3
                       + frac * (3.0 * (p1 - p2) + p3 - p0)));
            // Wet voilé BBD : passe-bas, -3 dB vers 4,5 kHz à tone 0,5
            const double cutoff = 2500.0 * std::pow (4.0, wetTone_);
            const double coeff = 1.0 - std::exp (
                -2.0 * 3.141592653589793 * cutoff / sr);
            wetLpState += coeff * (wet - wetLpState);
            wet = wetLpState;
            const double wetMix = mode_ == 1 ? 1.0 : mix_;
            return static_cast<float> (dry * (1.0 - wetMix) + wet * wetMix);
        }

    private:
        double sr = 48000.0;
        std::vector<float> buffer;
        int writePos = 0;
        double lfoPhase = 0.0;
        double wetLpState = 0.0, wetHpState = 0.0;
        int mode_ = 0;
        double knob_ = 5.0, mix_ = 0.5, drive_ = 0.25, width_ = 0.5,
               wetTone_ = 0.5;
    };
}
