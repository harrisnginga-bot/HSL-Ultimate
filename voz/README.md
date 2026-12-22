# VOZ — Résonance de basse (HSL Ultimate)

Plugin VST3 (Mac + Windows) et AU (Mac) pour Ableton Live, inspiré du
Little Labs Voice Of God analogique, reproduit depuis la documentation
de l'appareil et mesuré numériquement, avec des armes en plus :
affichage Hz + note musicale, courbe de réponse en direct, snap sur les
notes, mono-isation du bas, mix parallèle, presets kick/808/voix/basse.

## Le son
Passe-haut résonant à Q extrême : pic jusqu'à +18 dB, pente
-24 dB/octave sous le pic, retour progressif au plat au-dessus.
Centres 40/42/100/200 Hz, plages 18-60 / 20-62 / 50-180 / 100-305 Hz.
Knob Fréquence inversé comme l'original (horaire = plus bas),
Amplitude à course logarithmique avec relais à 10, Flat = réponse plate.

## Mesures (phase 1 du protocole HSL)
Pic mesuré +17,9 dB à 100 Hz amplitude max, -20,1 dB à 50 Hz,
pente ~-26 dB/octave, plat à amplitude 0 et en Flat.
Tests : `Tests/engine_test.cpp`, démo A/B : `Tests/demo_render.cpp`.

## Compilation
CMake + JUCE 8.0.10 (téléchargé automatiquement), ou GitHub Actions
Mac + Windows comme Tape Brake.
