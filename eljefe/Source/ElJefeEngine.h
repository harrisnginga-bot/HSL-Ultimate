#pragma once
#include <algorithm>
#include <cmath>

// Moteur "El Jefe" (HSL Ultimate) — compresseur vari-mu type RCA BA-6B /
// El Rey. Détecteur feedback (l'enveloppe lit la sortie, comme l'original),
// attaque de base 0,6 ms, release 0,33 s avec traîne double constante
// jusqu'à ~2 s en mode Dual, ratio progressif tendant vers 10:1, genou
// doux. Couleur : saturation tube/transformateur asymétrique + bosse de
// grave du préampli dosable (De-Bumpify continu, notre dépassement).
// Zéro latence, CPU faible, constantes affichées en ms.
namespace eljefe
{
    class Engine
    {
    public:
        void prepare (double sampleRate)
        {
            sr = sampleRate;
            envFast = envSlow = 0.0;
            grDb = 0.0;
            scHpState = 0.0;
            bumpState = 0.0;
        }

        // inputDb -24..+24 (drive), threshold 0..40, attackPos/releasePos 0..4
        // (Slow..Fast), dualRelease, scFilterHz 20..400, makeupDb 0..24,
        // bump 0..1 (bosse de grave), color 0..1
        void setParameters (double inputDb, double threshold, int attackPos,
                            int releasePos, bool dualRelease, double scFilterHz,
                            double makeupDb, double bump, double color)
        {
            inputDb_ = inputDb;
            threshold_ = std::clamp (threshold, 0.0, 40.0);
            attackPos_ = std::clamp (attackPos, 0, 4);
            releasePos_ = std::clamp (releasePos, 0, 4);
            dual_ = dualRelease;
            scFilterHz_ = std::clamp (scFilterHz, 20.0, 400.0);
            makeupDb_ = makeupDb;
            bump_ = std::clamp (bump, 0.0, 1.0);
            color_ = std::clamp (color, 0.0, 1.0);
        }

        double attackMs() const
        {
            static const double times[] = { 30.0, 10.0, 3.0, 1.2, 0.6 };
            return times[attackPos_];
        }
        double releaseMs() const
        {
            static const double times[] = { 1200.0, 700.0, 330.0, 180.0, 90.0 };
            return times[releasePos_];
        }
        double gainReductionDb() const { return grDb; }

        float processSample (float input, int)
        {
            const double inGain = std::pow (10.0, inputDb_ / 20.0);
            double x = input * inGain;

            // Couleur préampli : bosse de grave + saturation asymétrique
            const double bumpCoeff = 1.0 - std::exp (
                -2.0 * 3.141592653589793 * 90.0 / sr);
            bumpState += bumpCoeff * (x - bumpState);
            x += bump_ * 0.22 * std::tanh (2.0 * bumpState);
            x = std::tanh (x * (1.0 + color_ * 0.35)
                           + color_ * 0.05 * x * x) / (1.0 + color_ * 0.2);

            // Détecteur feedback : enveloppe sur la sortie compressée,
            // sidechain filtré passe-haut continu.
            const double scCoeff = 1.0 - std::exp (
                -2.0 * 3.141592653589793 * scFilterHz_ / sr);
            scHpState += scCoeff * (lastOut - scHpState);
            const double detector = std::abs (lastOut - scHpState);

            const double attackCoeff = 1.0 - std::exp (
                -1.0 / (attackMs() * 0.001 * sr));
            const double releaseCoeff = 1.0 - std::exp (
                -1.0 / (releaseMs() * 0.001 * sr));
            const double slowCoeff = 1.0 - std::exp (-1.0 / (2.0 * sr));

            // Double constante : rapide pour le corps, lente pour la traîne
            envFast += (detector > envFast ? attackCoeff : releaseCoeff)
                     * (detector - envFast);
            envSlow += (detector > envSlow ? attackCoeff : slowCoeff)
                     * (detector - envSlow);
            const double env = dual_ ? std::max (envFast, envSlow * 0.92)
                                     : envFast;

            // Gain computer vari-mu : seuil en dB, ratio progressif
            const double envDb = 20.0 * std::log10 (env + 1e-9);
            const double threshDb = -threshold_;
            const double over = envDb - threshDb;
            double targetGr = 0.0;
            if (over > 0.0)
            {
                // Ratio progressif : doux près du seuil, ~10:1 loin au-dessus
                const double slope = 0.35 + 0.55 * (1.0 - std::exp (-over / 12.0));
                targetGr = over * slope;
            }
            // Lissage du GR par les constantes (programme-dépendant)
            const double grCoeff = targetGr > grDb ? attackCoeff : releaseCoeff;
            grDb += grCoeff * (targetGr - grDb);

            const double gain = std::pow (10.0, (-grDb + makeupDb_) / 20.0);
            lastOut = x * gain;
            return static_cast<float> (lastOut);
        }

    private:
        double sr = 48000.0;
        double envFast = 0.0, envSlow = 0.0, grDb = 0.0;
        double scHpState = 0.0, bumpState = 0.0, lastOut = 0.0;
        double inputDb_ = 0.0, threshold_ = 20.0, scFilterHz_ = 80.0;
        double makeupDb_ = 0.0, bump_ = 0.5, color_ = 0.5;
        int attackPos_ = 3, releasePos_ = 2;
        bool dual_ = true;
    };
}
