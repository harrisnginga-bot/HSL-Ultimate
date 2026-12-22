#pragma once
#include <algorithm>
#include <cmath>

// Moteur "Azul" (HSL Ultimate) — compresseur optique type Tube-Tech CL 1B.
// Cellule optique à mémoire : release en deux pentes dépendante de
// l'historique, d'où 5-8 dB de réduction naturels sur voix. Modes Fixed
// (1 ms / 50 ms), Manual (attack 0,5-300 ms, release 0,05-10 s) et
// Fix/Man signature : attack fixe rapide, le knob Attack règle le délai
// avant reprise par le Release. Ratio 2:1-10:1, genou doux (pas le knee
// raide du Mk II), couleur tubes ECC83/ECC82 subtile sans push bas-médium,
// sidechain low-cut continu, parallèle aligné, zéro latence.
namespace azul
{
    class Engine
    {
    public:
        void prepare (double sampleRate)
        {
            sr = sampleRate;
            env = envMemory = 0.0;
            grDb = 0.0;
            scHpState = 0.0;
            holdCounter = 0.0;
        }

        // thresholdDb -40..+10 (référence -1 dB GR), ratio 2..10,
        // mode 0 Fixed,1 Manual,2 Fix/Man ; attackMs/releaseMs manuels
        // gainDb 0..30 make-up, scHz 20..400, color 0..1
        void setParameters (double thresholdDb, double ratio, int mode,
                            double attackMs, double releaseMs,
                            double gainDb, double scHz, double color)
        {
            thresholdDb_ = thresholdDb;
            ratio_ = std::clamp (ratio, 2.0, 10.0);
            mode_ = std::clamp (mode, 0, 2);
            attackMs_ = std::clamp (attackMs, 0.5, 300.0);
            releaseMs_ = std::clamp (releaseMs, 50.0, 10000.0);
            gainDb_ = gainDb;
            scHz_ = std::clamp (scHz, 20.0, 400.0);
            color_ = std::clamp (color, 0.0, 1.0);
        }

        double effectiveAttackMs() const
        {
            return mode_ == 1 ? attackMs_ : 1.0;
        }
        double effectiveReleaseMs() const
        {
            return mode_ == 0 ? 50.0 : releaseMs_;
        }
        double gainReductionDb() const { return grDb; }

        float processSample (float input, int)
        {
            // Couleur tubes : saturation asymétrique très douce, plate
            double x = std::tanh (input * (1.0 + color_ * 0.22)
                                  + color_ * 0.03 * input * input)
                     / (1.0 + color_ * 0.12);

            // Détecteur optique : enveloppe + mémoire de la cellule CdS
            const double scCoeff = 1.0 - std::exp (
                -2.0 * 3.141592653589793 * scHz_ / sr);
            scHpState += scCoeff * (input - scHpState);
            const double detector = std::abs (input - scHpState);

            const double attackCoeff = 1.0 - std::exp (
                -1.0 / (effectiveAttackMs() * 0.001 * sr));
            const double releaseCoeff = 1.0 - std::exp (
                -1.0 / (effectiveReleaseMs() * 0.001 * sr));
            // Mémoire : constante très lente, la cellule "se souvient"
            const double memoryCoeff = 1.0 - std::exp (-1.0 / (3.0 * sr));

            envMemory += memoryCoeff * (detector - envMemory);
            // Release programme-dépendante : plus l'historique est chargé,
            // plus la reprise est lente (deux pentes).
            const double memoryFactor = 1.0 / (1.0 + envMemory * 2.5);

            if (detector > env)
            {
                env += attackCoeff * (detector - env);
                holdCounter = 0.0;
            }
            else
            {
                // Fix/Man : délai avant reprise réglé par le knob Attack
                const double holdMs = mode_ == 2 ? attackMs_ : 0.0;
                holdCounter += 1000.0 / sr;
                if (holdCounter > holdMs)
                    env += releaseCoeff * memoryFactor * (detector - env);
            }

            // Gain computer, genou doux optique
            const double envDb = 20.0 * std::log10 (env + 1e-9);
            const double over = envDb - thresholdDb_;
            double targetGr = 0.0;
            if (over > -6.0)
            {
                const double knee = 12.0;
                const double soft = over > knee / 2.0 ? over
                    : std::pow (over + knee / 2.0, 2.0) / (2.0 * knee);
                targetGr = soft * (1.0 - 1.0 / ratio_);
            }
            const double grCoeff = targetGr > grDb ? attackCoeff
                                                   : releaseCoeff * memoryFactor;
            grDb += grCoeff * (targetGr - grDb);

            const double gain = std::pow (10.0, (-grDb + gainDb_) / 20.0);
            return static_cast<float> (x * gain);
        }

    private:
        double sr = 48000.0;
        double env = 0.0, envMemory = 0.0, grDb = 0.0;
        double scHpState = 0.0, holdCounter = 0.0;
        double thresholdDb_ = -20.0, ratio_ = 4.0;
        double attackMs_ = 10.0, releaseMs_ = 300.0;
        double gainDb_ = 0.0, scHz_ = 80.0, color_ = 0.5;
        int mode_ = 2;
    };
}
