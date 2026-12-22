#pragma once
#include <algorithm>
#include <cmath>

// Moteur "Tubo" (HSL Ultimate) — préampli tube type Manley.
// Modèle en étages : transformateur d'entrée -> 12AX7 (gain, asymétrique)
// -> 6414 (sortie fort courant, plus propre) -> transformateur de sortie.
// Le gain 40/45/50/55/60 dB est une contre-réaction négative variable :
// plus de gain = moins de feedback = plus d'harmoniques et de caractère,
// comme l'original. Chaleur = harmoniques paires basses, saturation
// asymétrique douce, transitoires préservés. Suréchantillonnage 4x.
namespace tubo
{
    class Engine
    {
    public:
        void prepare (double sampleRate)
        {
            sr = sampleRate;
            lpState = 0.0; hpState = 0.0; xfmrState = 0.0;
            prevIn = 0.0;
        }

        // gainStep 0..4 (40..60 dB), input 0..10, xfmr 0..1, lowCutHz 0/80/120
        void setParameters (int gainStep, double input, double xfmr,
                            double lowCutHz, double warmth)
        {
            gainStep_ = std::clamp (gainStep, 0, 4);
            input_ = std::clamp (input, 0.0, 10.0);
            xfmr_ = std::clamp (xfmr, 0.0, 1.0);
            lowCutHz_ = lowCutHz;
            warmth_ = std::clamp (warmth, 0.0, 1.0);
        }

        double feedbackAmount() const
        {
            // 40 dB : feedback fort, propre. 60 dB : feedback faible, coloré.
            return 0.85 - gainStep_ * 0.16;
        }

        // Étage tube asymétrique : tanh + terme pair (chaleur).
        static double tubeStage (double x, double drive, double asym)
        {
            const double y = std::tanh (drive * x + asym * x * x);
            return y;
        }

        double processOversampled (double x)
        {
            // Transformateur d'entrée : saturation surtout dans le grave
            // (inductance), léger voile dans l'aigu.
            const double xfmrCoeff = 1.0 - std::exp (
                -2.0 * 3.141592653589793 * 90.0 / (sr * 4.0));
            xfmrState += xfmrCoeff * (x - xfmrState);
            const double lowPart = xfmrState;
            const double driven = x + xfmr_ * 0.35 * std::tanh (2.2 * lowPart);

            const double inGain = 0.25 + (input_ / 10.0) * 2.4;
            const double fb = feedbackAmount();
            // Boucle de contre-réaction simplifiée : le feedback linéarise,
            // son absence laisse la courbe tube s'exprimer.
            double y = driven * inGain;
            const double stageDrive = 0.45 + gainStep_ * 0.13;
            const double asym = (0.09 + warmth_ * 0.24) * (1.0 - fb * 0.7);
            double wet = tubeStage (y, stageDrive, asym);
            wet = (1.0 - fb * 0.55) * wet + fb * 0.55 * std::tanh (y * 0.8);
            // 6414 : étage de sortie plus propre, fort courant
            wet = tubeStage (wet, 0.75, asym * 0.35);
            // Transformateur de sortie dosable
            wet += xfmr_ * 0.06 * std::tanh (3.0 * wet) * wet;
            return wet * 0.82;
        }

        float processSample (float input, int)
        {
            // Suréchantillonnage 4x par interpolation linéaire + moyenne
            double sum = 0.0;
            for (int i = 1; i <= 4; ++i)
            {
                const double x = prevIn + (input - prevIn) * (i / 4.0);
                sum += processOversampled (x);
            }
            prevIn = input;
            double y = sum / 4.0;
            // Low cut 80/120 Hz, 6 dB/oct comme l'original
            if (lowCutHz_ > 0.0)
            {
                const double coeff = 1.0 - std::exp (
                    -2.0 * 3.141592653589793 * lowCutHz_ / sr);
                hpState += coeff * (y - hpState);
                y = y - hpState;
            }
            return static_cast<float> (y);
        }

    private:
        double sr = 48000.0;
        double lpState = 0.0, hpState = 0.0, xfmrState = 0.0, prevIn = 0.0;
        int gainStep_ = 2;
        double input_ = 5.0, xfmr_ = 0.7, lowCutHz_ = 0.0, warmth_ = 0.5;
    };
}
