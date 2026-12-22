#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

// Moteur "Resorte" (HSL Ultimate) — spring reverb type AKG BX 20.
// Modèle 100 % algorithmique dispersif : cascades d'allpass dans des
// lignes à retard en feedback, comme le milieu torsionnel réel où les
// graves voyagent plus vite que les aigus sous fC (chirp montant, le
// drip). Deux tanks A sombre / B clair, decay par feedback motionnel
// électronique comme l'original, mais étendu 0,3-8 s + freeze là où UA
// s'arrête à 2-4,5 s avec rechargement d'IR. Zéro latence ajoutée.
namespace resorte
{
    struct Allpass
    {
        double x1 = 0.0, y1 = 0.0, coeff = 0.5;
        double process (double x)
        {
            const double y = -coeff * x + x1 + coeff * y1;
            x1 = x; y1 = y; return y;
        }
        void reset() { x1 = y1 = 0.0; }
    };

    struct Tank
    {
        std::vector<float> delay;
        int writePos = 0;
        Allpass allpasses[28];
        double lpState = 0.0;
        double delayMs = 67.0;

        void prepare (double sr, double ms, double dispersion, double bright)
        {
            delayMs = ms;
            delay.assign (static_cast<int> (sr * ms * 0.001) + 4, 0.0f);
            writePos = 0;
            lpState = 0.0;
            for (int i = 0; i < 28; ++i)
            {
                // Coefficients étalés : dispersion fréquentielle du ressort
                const double t = i / 27.0;
                allpasses[i].coeff = std::clamp (
                    dispersion * (0.25 + 0.55 * t) * (0.8 + bright * 0.3),
                    0.05, 0.92);
                allpasses[i].reset();
            }
        }

        double process (double input, double feedback, double dampCoeff)
        {
            const int size = static_cast<int> (delay.size());
            double wet = delay[writePos];
            for (auto& ap : allpasses) wet = ap.process (wet);
            lpState += dampCoeff * (wet - lpState);
            wet = lpState;
            delay[writePos] = static_cast<float> (input + wet * feedback);
            writePos = (writePos + 1) % size;
            return wet;
        }
    };

    class Engine
    {
    public:
        void prepare (double sampleRate)
        {
            sr = sampleRate;
            rebuild();
            predelayBuffer.assign (static_cast<int> (sr * 0.3) + 4, 0.0f);
            predelayPos = 0;
            bassState = trebleState = hpState = 0.0;
        }

        // tank 0=A sombre,1=B clair,2=A+B ; decaySec 0.3..8 (99=freeze)
        // predelayMs 0..250, bassDb/trebleDb, lowCut, drive, boing 0..1
        void setParameters (int tank, double decaySec, double predelayMs,
                            double bassDb, double trebleDb, bool lowCut,
                            double drive, double boing)
        {
            const bool needRebuild = tank != tank_ || std::abs (boing - boing_) > 0.02;
            tank_ = tank; decaySec_ = decaySec; predelayMs_ = predelayMs;
            bassDb_ = bassDb; trebleDb_ = trebleDb; lowCut_ = lowCut;
            drive_ = std::clamp (drive, 0.0, 1.0);
            boing_ = std::clamp (boing, 0.0, 1.0);
            if (needRebuild) rebuild();
        }

        void rebuild()
        {
            const double bright = tank_ == 1 ? 1.0 : 0.35;
            tanks[0].prepare (sr, 67.0, 0.45 + boing_ * 0.5, bright);
            tanks[1].prepare (sr, 89.0, 0.40 + boing_ * 0.5, bright);
        }

        double feedbackFor (double delayMs) const
        {
            if (decaySec_ > 20.0) return 0.995;  // freeze
            return std::pow (10.0, -3.0 * (delayMs * 0.001) / decaySec_);
        }

        float processSample (float input, int)
        {
            // Predelay
            const int pSize = static_cast<int> (predelayBuffer.size());
            predelayBuffer[predelayPos] = input;
            const int pDelay = static_cast<int> (predelayMs_ * 0.001 * sr);
            const int pRead = (predelayPos - pDelay + pSize * 2) % pSize;
            const double pre = predelayBuffer[pRead];
            predelayPos = (predelayPos + 1) % pSize;

            double driven = std::tanh (pre * (1.0 + drive_ * 2.5))
                          / (1.0 + drive_ * 0.8);
            const double damp = tank_ == 1 ? 0.55 : 0.30;
            double wet = 0.0;
            if (tank_ != 1)
                wet += tanks[0].process (driven, feedbackFor (67.0), damp) * 0.7;
            if (tank_ != 0)
                wet += tanks[1].process (driven, feedbackFor (89.0), damp) * 0.7;

            // EQ du wet : bass shelf ~150 Hz, treble shelf ~5 kHz
            const double bassCoeff = 1.0 - std::exp (
                -2.0 * 3.141592653589793 * 150.0 / sr);
            bassState += bassCoeff * (wet - bassState);
            wet += bassState * (std::pow (10.0, bassDb_ / 20.0) - 1.0);
            const double trebCoeff = 1.0 - std::exp (
                -2.0 * 3.141592653589793 * 5000.0 / sr);
            trebleState += trebCoeff * (wet - trebleState);
            wet += (wet - trebleState) * (std::pow (10.0, trebleDb_ / 20.0) - 1.0);
            if (lowCut_)
            {
                const double hpCoeff = 1.0 - std::exp (
                    -2.0 * 3.141592653589793 * 80.0 / sr);
                hpState += hpCoeff * (wet - hpState);
                wet = wet - hpState;
            }
            return static_cast<float> (std::tanh (wet * 3.5));
        }

    private:
        double sr = 48000.0;
        Tank tanks[2];
        std::vector<float> predelayBuffer;
        int predelayPos = 0;
        double bassState = 0.0, trebleState = 0.0, hpState = 0.0;
        int tank_ = 2;
        double decaySec_ = 3.0, predelayMs_ = 50.0;
        double bassDb_ = 0.0, trebleDb_ = 0.0;
        double drive_ = 0.2, boing_ = 0.5;
        bool lowCut_ = true;
    };
}
