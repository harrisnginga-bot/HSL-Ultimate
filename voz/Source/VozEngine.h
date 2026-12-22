#pragma once

#include <algorithm>
#include <cmath>

// Moteur "VOZ" — résonance de basse type Little Labs VOG, reproduit depuis
// la documentation de l'appareil analogique et mesuré numériquement :
//  - passe-haut résonant à Q très élevé, pic jusqu'à +18 dB
//  - pente -24 dB/octave sous le pic, retour progressif au plat au-dessus
//  - centres 40 / 42 / 100 / 200 Hz, plages 18-60 / 20-62 / 50-180 / 100-305
//  - knob Frequency inversé (horaire = fréquence plus basse), centre à 5
//  - Amplitude à course logarithmique extrême, relais à 10 (dernier boost)
//  - Amplitude à 0 = réponse plate, comme le bouton Flat de l'original
//
// Modèle : deux biquads passe-haut en cascade (phase minimale, comme
// l'analogique). Le premier porte la résonance (Q lié au pic visé), le
// second, accordé légèrement plus bas, complète la pente à -24 dB/oct.
namespace voz
{
    struct CenterRange { double minHz, centerHz, maxHz; };

    inline CenterRange centerRange (int centerIndex)
    {
        static const CenterRange ranges[4] = {
            { 18.0, 40.0, 60.0 },    // 40 et 100 éteints
            { 20.0, 42.0, 62.0 },    // 40 allumé
            { 50.0, 100.0, 180.0 },  // 100 allumé
            { 100.0, 200.0, 305.0 }  // 40 + 100 allumés
        };
        return ranges[std::clamp (centerIndex, 0, 3)];
    }

    // Knob 0..10, inversé : 0 = fréquence max, 5 = centre, 10 = min.
    // Interpolation logarithmique par morceaux, comme un potentiomètre
    // de fréquence analogique.
    inline double knobToHz (double knob, int centerIndex)
    {
        const auto r = centerRange (centerIndex);
        knob = std::clamp (knob, 0.0, 10.0);
        if (knob <= 5.0)
        {
            const double t = knob / 5.0;  // 0 -> max, 1 -> centre
            return std::exp (std::log (r.maxHz)
                             + t * (std::log (r.centerHz) - std::log (r.maxHz)));
        }
        const double t = (knob - 5.0) / 5.0;  // 0 -> centre, 1 -> min
        return std::exp (std::log (r.centerHz)
                         + t * (std::log (r.minHz) - std::log (r.centerHz)));
    }

    // Amplitude 0..10 -> pic en dB. Course log extrême de l'original :
    // l'essentiel du boost arrive en fin de course, avec le relais à 10.
    inline double amplitudeToDb (double amplitude)
    {
        amplitude = std::clamp (amplitude, 0.0, 10.0);
        double db = 18.0 * std::pow (amplitude / 10.0, 1.8);
        if (amplitude > 9.7)  // relais : dernier coup de boost
            db += (amplitude - 9.7) / 0.3 * 0.8;
        return std::min (db, 18.8);
    }

    struct Biquad
    {
        double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
        double x1 = 0.0, x2 = 0.0, y1 = 0.0, y2 = 0.0;

        void setHighPass (double fc, double q, double sampleRate)
        {
            const double w = 2.0 * 3.14159265358979323846 * fc / sampleRate;
            const double alpha = std::sin (w) / (2.0 * q);
            const double c = std::cos (w);
            const double a0 = 1.0 + alpha;
            b0 = ((1.0 + c) * 0.5) / a0;
            b1 = (-(1.0 + c)) / a0;
            b2 = ((1.0 + c) * 0.5) / a0;
            a1 = (-2.0 * c) / a0;
            a2 = (1.0 - alpha) / a0;
        }

        double process (double x)
        {
            const double y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
            x2 = x1; x1 = x;
            y2 = y1; y1 = y;
            return y;
        }

        void reset() { x1 = x2 = y1 = y2 = 0.0; }
    };

    class Engine
    {
    public:
        void prepare (double sampleRate)
        {
            sr = sampleRate;
            reset();
            updateCoefficients (true);
        }

        void reset()
        {
            for (auto& ch : channels)
                for (auto& b : ch)
                    b.reset();
        }

        // amplitude 0..10, freqKnob 0..10, center 0..3, flat = réponse plate
        void setParameters (double amplitude, double freqKnob, int center,
                            bool flat)
        {
            targetAmplitude = amplitude;
            targetHz = knobToHz (freqKnob, center);
            targetFlat = flat;
        }

        // Réglage direct en Hz (mode étendu / snap note), hors plages centre.
        void setParametersHz (double amplitude, double hz, bool flat)
        {
            targetAmplitude = amplitude;
            targetHz = std::clamp (hz, 12.0, 600.0);
            targetFlat = flat;
        }

        double currentHz() const { return smoothedHz; }
        double currentPeakDb() const { return amplitudeToDb (smoothedAmplitude); }

        float processSample (float input, int channel)
        {
            if (channel == 0)
                smoothParameters();

            const double wet = wetAmount();
            double y = channels[std::clamp (channel, 0, 1)][0].process (input);
            y = channels[std::clamp (channel, 0, 1)][1].process (y);
            return static_cast<float> (input * (1.0 - wet) + y * wet);
        }

    private:
        double wetAmount() const
        {
            if (targetFlat)
                return 0.0;
            // Amplitude à 0 = plat, comme l'original ; fondu sur le
            // premier point et demi de course pour éviter tout saut.
            return std::clamp (smoothedAmplitude / 1.5, 0.0, 1.0);
        }

        void smoothParameters()
        {
            const double coeff = 1.0 - std::exp (-1.0 / (0.02 * sr));  // 20 ms
            smoothedAmplitude += coeff * (targetAmplitude - smoothedAmplitude);
            smoothedHz = std::exp (std::log (smoothedHz)
                                   + coeff * (std::log (targetHz)
                                              - std::log (smoothedHz)));
            if (++samplesSinceUpdate >= 16)
            {
                samplesSinceUpdate = 0;
                updateCoefficients (false);
            }
        }

        void updateCoefficients (bool force)
        {
            if (! force && std::abs (smoothedHz - lastCoeffHz) < 0.01
                && std::abs (smoothedAmplitude - lastCoeffAmp) < 0.001)
                return;
            lastCoeffHz = smoothedHz;
            lastCoeffAmp = smoothedAmplitude;

            const double peakDb = amplitudeToDb (smoothedAmplitude);
            const double q = std::max (0.71, std::pow (10.0, peakDb / 20.0));
            for (auto& ch : channels)
            {
                ch[0].setHighPass (smoothedHz, q, sr);
                ch[1].setHighPass (smoothedHz * 0.94, 0.85, sr);
            }
        }

        double sr = 48000.0;
        double targetAmplitude = 0.0, targetHz = 40.0;
        bool targetFlat = false;
        double smoothedAmplitude = 0.0, smoothedHz = 40.0;
        double lastCoeffHz = -1.0, lastCoeffAmp = -1.0;
        int samplesSinceUpdate = 0;
        Biquad channels[2][2];
    };
}
