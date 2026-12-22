#pragma once
#include <algorithm>
#include <cmath>

// Moteur "Densidad" (HSL Ultimate) — waveshaper type Oxford Inflator.
// Courbe polynomiale de Paul Frindle, rétro-ingéniérée et confirmée par
// null tests publics : f(1)=1 pour tout Curve, pente 1..2 à l'origine,
// tangente quasi nulle en haut. Symétrie impaire = harmoniques impaires.
// Dépassement de l'original : anti-aliasing ADAA (intégrale analytique du
// polynôme) là où l'original n'a aucun oversampling, plus un contrôle
// Symmetry qui ajoute des harmoniques paires (chaleur tube) en option.
namespace densidad
{
    struct CurveCoeffs { double a, b, c, d; };

    inline CurveCoeffs coeffsForCurve (double curve)  // -50..+50
    {
        curve = std::clamp (curve, -50.0, 50.0);
        return { 1.0 + (curve + 50.0) / 100.0,
                 -curve / 50.0,
                 (curve - 50.0) / 100.0,
                 1.0 / 16.0 - curve / 400.0 + curve * curve / 40000.0 };
    }

    // f(x) pour x dans [0,1], appliquée en symétrie impaire.
    inline double shape (double x, const CurveCoeffs& k)
    {
        const double x2 = x * x;
        return k.a * x + k.b * x2 + k.c * x2 * x
             - k.d * (x2 - 2.0 * x2 * x + x2 * x2);
    }

    // Antidérivée F(x) de f, pour l'ADAA d'ordre 1.
    inline double shapeIntegral (double x, const CurveCoeffs& k)
    {
        const double x2 = x * x, x3 = x2 * x, x4 = x3 * x, x5 = x4 * x;
        return k.a * x2 / 2.0 + k.b * x3 / 3.0 + k.c * x4 / 4.0
             - k.d * (x3 / 3.0 - x4 / 2.0 + x5 / 5.0);
    }

    class Engine
    {
    public:
        void prepare (double) { reset(); }
        void reset() { prevX[0] = prevX[1] = 0.0; }

        // curve -50..+50, symmetry 0..1 (harmoniques paires), clip0dBr
        void setParameters (double curve, double symmetry, bool clip0dBr,
                            bool antiAlias)
        {
            coeffs = coeffsForCurve (curve);
            symmetry_ = std::clamp (symmetry, 0.0, 1.0);
            clip_ = clip0dBr;
            antiAlias_ = antiAlias;
        }

        double shapeSigned (double x) const
        {
            const double ax = std::abs (x);
            double y;
            if (ax <= 1.0)
                y = shape (ax, coeffs);
            else if (clip_)
                y = 1.0;  // plafond 0 dBr
            else
            {
                // Repli de l'excès jusqu'à +6 dBr, comme l'original.
                const double excess = std::min (ax - 1.0, 1.0);
                y = 1.0 - 0.25 * excess * excess;  // repli doux, +6 dBr absorbé
            }
            double out = std::copysign (y, x);
            // Symmetry : terme pair doux, chaleur tube, dosé et borné.
            out += symmetry_ * 0.12 * (x * x) * (1.0 - std::min (ax, 1.0));
            return out;
        }

        float processSample (float input, int channel)
        {
            const int ch = std::clamp (channel, 0, 1);
            const double x = input;
            double y;
            if (antiAlias_ && std::abs (x) <= 1.0 && std::abs (prevX[ch]) <= 1.0
                && symmetry_ < 0.001)
            {
                // ADAA1 : l'antiderivee de la fonction impaire est
                // F(|x|), car d/dx F(|x|) = sign(x) f(|x|).
                if (std::abs (x - prevX[ch]) < 1e-7)
                    y = shapeSigned (x);
                else
                    y = (shapeIntegral (std::abs (x), coeffs)
                         - shapeIntegral (std::abs (prevX[ch]), coeffs))
                      / (x - prevX[ch]);
            }
            else
            {
                y = shapeSigned (x);
            }
            prevX[ch] = x;
            return static_cast<float> (y);
        }

    private:
        CurveCoeffs coeffs = coeffsForCurve (0.0);
        double symmetry_ = 0.0;
        bool clip_ = true;
        bool antiAlias_ = true;
        double prevX[2] = { 0.0, 0.0 };
    };
}
