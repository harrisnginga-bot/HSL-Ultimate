#pragma once

// ============================================================================
//  TapeStopEngine — moteur DSP "record stop / Vari-Fi" temps réel.
//
//  Principe : l'entrée est écrite en continu dans un buffer circulaire.
//  Une tête de lecture avance à vitesse variable (rate) :
//    rate = 1.0  -> lecture normale
//    rate -> 0   -> le pitch et le tempo s'effondrent jusqu'à l'arrêt
//                   (exactement l'effet Vari-Fi / tape stop de la vidéo)
//    rate 0 -> 1 -> redémarrage type platine / magnétophone
//    rate > 1    -> rattrapage (pitch up) ou vari-speed manuel
//
//  Ce fichier ne dépend d'aucun framework : il est testable seul
//  (voir Tests/engine_test.cpp) et réutilisable hors JUCE.
// ============================================================================

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace tapebrake
{

enum class ResyncMode
{
    catchUp = 0,   // après le redémarrage, accélère (>1x) pour recoller au direct
    stayDelayed,   // reste décalé du retard accumulé (comme une bande)
    crossfade      // après le redémarrage, fondu enchaîné vers le direct
};

struct Parameters
{
    bool       stopEngaged = false;  // true = freinage / arrêté
    double     stopTimeSec  = 0.8;   // durée du freinage
    double     startTimeSec = 0.8;   // durée du redémarrage
    double     curve        = -0.67; // -1..+1, forme de la rampe.
                                     // -0,67 = exposant 0,5 = rampe Vari-Fi
                                     // (voir test 8 et DOC_OFFICIELLE_VOIX)
    double     speed        = 1.0;   // vari-speed manuel (0..2), hors stop
    ResyncMode resyncMode   = ResyncMode::crossfade; // retour sur la grille
    double     darken       = 0.6;   // 0..1, assombrissement quand ça ralentit
    double     mix          = 1.0;   // 0 = dry, 1 = wet
    double     outputGain   = 1.0;   // linéaire
};

class TapeStopEngine
{
public:
    static constexpr int kBaseLagSamples = 512;   // latence fixe rapportée à l'hôte

    void prepare (double sampleRate, int numChannels)
    {
        sr = sampleRate > 0.0 ? sampleRate : 48000.0;
        channels = std::clamp (numChannels, 1, 2);

        // 16 s de buffer : largement assez pour des freinages répétés
        // en mode "rester décalé" avant resync forcée.
        bufferSize = static_cast<int> (sr * 16.0);
        buffer.assign (static_cast<std::size_t> (channels),
                       std::vector<float> (static_cast<std::size_t> (bufferSize), 0.0f));
        lpState.assign (static_cast<std::size_t> (channels), 0.0f);
        reset();
    }

    void reset()
    {
        for (auto& ch : buffer)
            std::fill (ch.begin(), ch.end(), 0.0f);
        std::fill (lpState.begin(), lpState.end(), 0.0f);

        writePos = 0.0;                       // position absolue d'écriture
        readPos  = -static_cast<double> (kBaseLagSamples);
        rate = 1.0;
        state = State::playing;
        rampPhase = 0.0;
        rampFromRate = 1.0;
        rampToRate = 1.0;
        rampDurationSamples = 1.0;
        lastStopEngaged = false;
        crossfadeActive = false;
        crossfadePos = 0;
        crossfadeLength = 1;
        crossfadeFromPos = 0.0;
        crossfadeToPos = 0.0;
        lpAlpha = 1.0;
        samplesSinceAlphaUpdate = 1000;
    }

    int getLatencySamples() const { return kBaseLagSamples; }
    double getCurrentRate() const { return rate; }
    double getLagSamples() const { return writePos - readPos; }
    bool isStopped() const { return state == State::stopped; }

    // Demande de resync immédiate (bouton / automation) : fondu vers le direct.
    void requestResync()
    {
        if (state == State::playing && ! crossfadeActive)
            startCrossfade();
    }

    // Traite un échantillon stéréo (ou mono : inR ignoré, outR = outL).
    void processSample (float inL, float inR, float& outL, float& outR,
                        const Parameters& p)
    {
        // --- écriture -------------------------------------------------------
        buffer[0][wrapIndex (writePos)] = inL;
        if (channels > 1)
            buffer[1][wrapIndex (writePos)] = inR;

        // --- machine à états du frein --------------------------------------
        updateRate (p);

        // --- lecture wet ----------------------------------------------------
        const double wetGain = stopFadeGain();
        float wetL = readInterpolated (0, readPos);
        float wetR = channels > 1 ? readInterpolated (1, readPos) : wetL;

        if (crossfadeActive)
        {
            const double t = static_cast<double> (crossfadePos)
                           / static_cast<double> (crossfadeLength);
            const double gOld = std::cos (t * kHalfPi);
            const double gNew = std::sin (t * kHalfPi);
            const float newL = readInterpolated (0, crossfadeToPos);
            const float newR = channels > 1 ? readInterpolated (1, crossfadeToPos) : newL;
            wetL = static_cast<float> (wetL * gOld + newL * gNew);
            wetR = static_cast<float> (wetR * gOld + newR * gNew);

            crossfadeToPos += 1.0;   // la tête "direct" avance à 1x
            if (++crossfadePos >= crossfadeLength)
            {
                crossfadeActive = false;
                readPos = crossfadeToPos;   // on adopte la tête direct
            }
        }

        wetL = static_cast<float> (wetL * wetGain);
        wetR = static_cast<float> (wetR * wetGain);

        // --- assombrissement lié à la vitesse (le son devient sourd) -------
        applyDarken (wetL, wetR, p.darken);

        // --- dry aligné en latence (pas de comb filtering en mix partiel) --
        const double dryPos = writePos - static_cast<double> (kBaseLagSamples);
        const float dryL = readInterpolated (0, dryPos);
        const float dryR = channels > 1 ? readInterpolated (1, dryPos) : dryL;

        const double mix = std::clamp (p.mix, 0.0, 1.0);
        outL = static_cast<float> ((dryL * (1.0 - mix) + wetL * mix) * p.outputGain);
        outR = static_cast<float> ((dryR * (1.0 - mix) + wetR * mix) * p.outputGain);

        // --- avance des têtes ----------------------------------------------
        readPos += rate;
        writePos += 1.0;
        guardLag();
    }

private:
    enum class State { playing, stopping, stopped, starting, catchingUp };

    static constexpr double kHalfPi = 1.5707963267948966;

    // Forme de rampe : curve -1..+1 -> exposant 0.35..2.8
    //   exposant > 1 : chute rapide au début, longue traîne grave
    //   exposant < 1 : tient la vitesse puis s'effondre à la fin
    static double curveExponent (double curve)
    {
        return std::exp (std::clamp (curve, -1.0, 1.0) * 1.03); // e^±1.03 ≈ 0.36..2.8
    }

    void beginRamp (State newState, double toRate, double durationSec)
    {
        state = newState;
        rampFromRate = rate;
        rampToRate = toRate;
        rampPhase = 0.0;
        rampDurationSamples = std::max (1.0, durationSec * sr);
    }

    void updateRate (const Parameters& p)
    {
        // Front montant/descendant du bouton STOP
        if (p.stopEngaged && ! lastStopEngaged && state != State::stopped
            && state != State::stopping)
        {
            crossfadeActive = false;
            beginRamp (State::stopping, 0.0, std::max (0.01, p.stopTimeSec));
        }
        else if (! p.stopEngaged && lastStopEngaged
                 && (state == State::stopped || state == State::stopping))
        {
            beginRamp (State::starting, std::clamp (p.speed, 0.0, 2.0),
                       std::max (0.01, p.startTimeSec));
        }
        lastStopEngaged = p.stopEngaged;

        const double k = curveExponent (p.curve);

        switch (state)
        {
            case State::stopping:
            {
                rampPhase += 1.0 / rampDurationSamples;
                if (rampPhase >= 1.0)
                {
                    rate = 0.0;
                    state = State::stopped;
                }
                else
                {
                    rate = rampFromRate * std::pow (1.0 - rampPhase, k);
                }
                break;
            }
            case State::starting:
            {
                rampPhase += 1.0 / rampDurationSamples;
                if (rampPhase >= 1.0)
                {
                    rate = rampToRate;
                    // Que faire du retard accumulé pendant l'arrêt ?
                    const double lag = writePos - readPos;
                    if (p.resyncMode == ResyncMode::catchUp
                        && lag > kBaseLagSamples + sr * 0.02)
                        state = State::catchingUp;
                    else if (p.resyncMode == ResyncMode::crossfade
                             && lag > kBaseLagSamples + sr * 0.02)
                    {
                        state = State::playing;
                        startCrossfade();
                    }
                    else
                        state = State::playing;
                }
                else
                {
                    // Speed Up facon Vari-Fi : miroir temporel exact du
                    // Slow Down (rate = phase^k), pas un ease-out generique.
                    // Avec k = 0,5, la vitesse moyenne sur la rampe vaut
                    // 2/3 dans les deux sens : c'est la signature des modes
                    // Fit To / Extend de Vari-Fi (source consommee = 2/3
                    // de la duree rendue, clip Extend = 150 %).
                    const double shape = std::pow (rampPhase, k);
                    rate = rampFromRate + (rampToRate - rampFromRate) * shape;
                }
                break;
            }
            case State::catchingUp:
            {
                const double lag = writePos - readPos;
                const double excessSec = (lag - kBaseLagSamples) / sr;
                if (excessSec <= 0.001)
                {
                    rate = std::clamp (p.speed, 0.0, 2.0);
                    state = State::playing;
                }
                else
                {
                    // Jusqu'à 2x, proportionnel au retard restant : le pitch
                    // remonte au-dessus de la normale puis se repose.
                    rate = std::clamp (p.speed, 0.0, 2.0)
                         + std::min (1.0, excessSec * 1.6);
                }
                break;
            }
            case State::playing:
            {
                // Vari-speed manuel, lissé (~30 ms) pour éviter le zipper.
                const double target = std::clamp (p.speed, 0.0, 2.0);
                const double coeff = 1.0 - std::exp (-1.0 / (0.030 * sr));
                rate += (target - rate) * coeff;
                if (std::abs (rate - target) < 1e-5)
                    rate = target;
                break;
            }
            case State::stopped:
                rate = 0.0;
                break;
        }
    }

    // Évite le DC / clic quand la tête est figée : fondu sur les derniers %.
    double stopFadeGain() const
    {
        if (state == State::stopped)
            return 0.0;
        const double g = std::clamp (rate / 0.06, 0.0, 1.0);
        return g * g * (3.0 - 2.0 * g);   // smoothstep
    }

    void startCrossfade()
    {
        crossfadeActive = true;
        crossfadePos = 0;
        crossfadeLength = std::max (64, static_cast<int> (sr * 0.04)); // 40 ms
        crossfadeFromPos = readPos;
        crossfadeToPos = writePos - static_cast<double> (kBaseLagSamples);
    }

    // Garde-fous : ne jamais lire le futur, ne jamais dépasser le buffer.
    void guardLag()
    {
        const double lag = writePos - readPos;
        const double minLag = 4.0;
        const double maxLag = static_cast<double> (bufferSize) - sr * 0.5;

        if (lag < minLag)
            readPos = writePos - minLag;              // speed > 1 trop longtemps
        else if (lag > maxLag && state == State::stopped)
            readPos = writePos - maxLag;               // inaudible (sortie à 0) :
                                                       // évite de relire du buffer écrasé
        else if (lag > maxLag && state == State::playing && ! crossfadeActive)
            startCrossfade();                          // resync forcée propre
    }

    int wrapIndex (double absolutePos) const
    {
        long long i = static_cast<long long> (std::floor (absolutePos));
        long long m = i % bufferSize;
        if (m < 0)
            m += bufferSize;
        return static_cast<int> (m);
    }

    float sampleAt (int channel, double absolutePos) const
    {
        if (absolutePos < -static_cast<double> (bufferSize))
            return 0.0f;
        return buffer[static_cast<std::size_t> (channel)]
                     [static_cast<std::size_t> (wrapIndex (absolutePos))];
    }

    // Interpolation cubique Catmull-Rom : propre aux vitesses lentes,
    // là où l'effet vit.
    float readInterpolated (int channel, double pos) const
    {
        const double floorPos = std::floor (pos);
        const double frac = pos - floorPos;
        const double y0 = sampleAt (channel, floorPos - 1.0);
        const double y1 = sampleAt (channel, floorPos);
        const double y2 = sampleAt (channel, floorPos + 1.0);
        const double y3 = sampleAt (channel, floorPos + 2.0);

        const double a = -0.5 * y0 + 1.5 * y1 - 1.5 * y2 + 0.5 * y3;
        const double b = y0 - 2.5 * y1 + 2.0 * y2 - 0.5 * y3;
        const double c = -0.5 * y0 + 0.5 * y2;
        return static_cast<float> (((a * frac + b) * frac + c) * frac + y1);
    }

    void applyDarken (float& l, float& r, double darken)
    {
        if (darken <= 0.001)
            return;

        if (++samplesSinceAlphaUpdate >= 32)
        {
            samplesSinceAlphaUpdate = 0;
            const double r_ = std::max (rate, 0.001);
            double cutoff = 19000.0 * std::pow (r_, darken * 1.6);
            cutoff = std::clamp (cutoff, 50.0, 19000.0);
            lpAlpha = 1.0 - std::exp (-2.0 * kHalfPi * 2.0 * cutoff / sr);
            lpAlpha = std::clamp (lpAlpha, 0.0, 1.0);
        }

        lpState[0] += static_cast<float> (lpAlpha * (l - lpState[0]));
        l = lpState[0];
        if (channels > 1)
        {
            lpState[1] += static_cast<float> (lpAlpha * (r - lpState[1]));
            r = lpState[1];
        }
        else
        {
            r = l;
        }
    }

    double sr = 48000.0;
    int channels = 2;
    int bufferSize = 0;
    std::vector<std::vector<float>> buffer;
    std::vector<float> lpState;

    double writePos = 0.0;
    double readPos = 0.0;
    double rate = 1.0;

    State state = State::playing;
    double rampPhase = 0.0;
    double rampFromRate = 1.0;
    double rampToRate = 1.0;
    double rampDurationSamples = 1.0;
    bool lastStopEngaged = false;

    bool crossfadeActive = false;
    int crossfadePos = 0;
    int crossfadeLength = 1;
    double crossfadeFromPos = 0.0;
    double crossfadeToPos = 0.0;

    double lpAlpha = 1.0;
    int samplesSinceAlphaUpdate = 1000;
};

} // namespace tapebrake
