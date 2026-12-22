# Tape Brake — Record Stop / Start (Mac + Windows, Ableton)

Plugin d'effet qui reproduit en **temps réel** l'effet de la vidéo
(record stop avec Vari-Fi dans Pro Tools) : le pitch et le tempo
s'effondrent jusqu'à l'arrêt complet, comme un vinyle qu'on freine ou un
magnétophone qu'on éteint, puis redémarrent en remontant.

Différence avec Vari-Fi : Vari-Fi est *offline* (on sélectionne un bout
d'audio dans Pro Tools, il le réécrit). Tape Brake est un vrai plugin
temps réel : on le pose sur une piste dans Ableton et on **automatise le
bouton STOP** sur la timeline, exactement là où on veut la transition.
Formats : **VST3** (Mac + Windows) et **Audio Unit** (Mac).

## Les contrôles

| Contrôle | Rôle |
|---|---|
| **STOP / START** | Le bouton principal. STOP = freinage jusqu'au silence, START = redémarrage. C'est lui qu'on automatise. |
| **Freinage** | Durée de l'arrêt (0,03 à 4 s). 0,7 s ≈ vinyle, 2,5 s ≈ magnétophone fatigué. |
| **Redémarrage** | Durée de la remontée en vitesse. |
| **Courbe** | Forme de la rampe. À droite : chute rapide puis longue traîne grave. À gauche : tient la vitesse puis s'effondre d'un coup. |
| **Vitesse** | Vari-speed manuel 0–200 % (hors STOP). Automatisable pour des pitch dives dessinés à la main, façon platine. |
| **Sombre** | Assombrissement lié à la vitesse : plus ça ralentit, plus le son devient sourd, comme une vraie bande. |
| **Mix** | Dry/wet. À 50 % on obtient un effet de doublage qui plonge sous le signal sec. |
| **Sortie** | Gain de sortie (-24 à +12 dB). |
| **Après redémarrage** | Que faire du retard accumulé pendant l'arrêt (voir ci-dessous). |
| **Resync** | Bouton pour recoller au direct immédiatement (fondu de 40 ms). |

### Les 3 modes « Après redémarrage »

Pendant le freinage et l'arrêt, le plugin accumule du retard par rapport
au direct (c'est physique : la bande a ralenti). Au redémarrage :

- **Crossfade direct** (défaut) : une fois revenu à 100 %, fondu enchaîné
  de 40 ms vers le direct. On retombe **sur la grille**, idéal pour les
  transitions dans Ableton.
- **Rattrapage pitch-up** : accélère au-delà de 100 % (jusqu'à 200 %)
  pour rattraper le retard, puis se repose. Le pitch dépasse la normale :
  effet « speed up » très Vari-Fi.
- **Rester décalé** : garde le retard, comme une vraie bande. Bouton
  Resync quand on veut recoller.

### Presets intégrés

**Vinyl** (0,7 s), **Tape long** (2,5 s), **Scratch** (0,18 s, stop sec
façon DJ), **Power down** (4 s, extinction totale).

## Utilisation dans Ableton Live

1. Pose **Tape Brake** sur la piste (ou le master, ou un return) à
   l'endroit de la transition.
2. Déplie l'automation de la piste, choisis **Tape Brake → STOP**.
3. Dessine **STOP = On** au moment où le freinage doit *commencer*,
   puis **STOP = Off** au moment où ça doit repartir.
   Astuce grille : si tu veux le silence pile sur le temps 1 et que ton
   freinage dure 0,8 s, mets le On 0,8 s avant le temps 1.
4. Pour imprimer l'effet dans l'audio : geler/aplatir la piste, ou
   rééchantillonner (resampling) vers une piste audio.

Idées : stop sur la prod seule pendant que la voix continue (ou
l'inverse), stop très court (Scratch) sur des fins de phrases,
automatisation de **Vitesse** pour des ralentis dessinés sur mesure,
Mix à 50 % pour un effet de chute en arrière-plan.

Note : le plugin déclare une latence fixe de 512 échantillons
(~11 ms à 48 kHz), compensée automatiquement par Ableton.

## Installer le plugin compilé

- **Mac** : copier `Tape Brake.vst3` dans
  `~/Library/Audio/Plug-Ins/VST3/` et/ou `Tape Brake.component` dans
  `~/Library/Audio/Plug-Ins/Components/`, puis relancer le scan des
  plugins dans Ableton (Préférences → Plug-ins).
  Le binaire Mac est **universel** (Apple Silicon + Intel).
- **Windows** : copier `Tape Brake.vst3` dans
  `C:\Program Files\Common Files\VST3\`, puis rescan dans Ableton.

Les builds ne sont pas signés : sur Mac, si Gatekeeper bloque, lancer
une fois dans le Terminal :
`xattr -cr ~/Library/Audio/Plug-Ins/VST3/"Tape Brake.vst3"`
(et pareil pour le `.component`). Pour une distribution publique, il
faudra signature + notarisation Apple, et vérifier les licences JUCE et
VST3 (Steinberg) selon l'usage commercial ou non.

## Compiler

Prérequis : CMake ≥ 3.22 et un compilateur C++17
(Xcode sur Mac, Visual Studio 2022 sur Windows). JUCE 8.0.10 est
téléchargé automatiquement au premier configure.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

Résultat dans `build/TapeBrake_artefacts/Release/` (VST3, AU sur Mac,
plus une version Standalone pour tester hors Ableton).

Pour installer automatiquement dans le dossier plugins utilisateur à
chaque build, ajouter `-DTAPEBRAKE_COPY_AFTER_BUILD=ON` au configure.

### Compiler sans rien installer (GitHub Actions)

Le projet contient `.github/workflows/build.yml` : en poussant ce
dossier sur un dépôt GitHub, l'onglet **Actions** produit deux
artefacts téléchargeables, `TapeBrake-macOS` (AU + VST3 universel) et
`TapeBrake-Windows` (VST3). C'est le moyen le plus simple d'obtenir les
deux plateformes depuis une seule machine.

## Tester le moteur DSP

Le cœur de l'effet (`Source/TapeStopEngine.h`) ne dépend d'aucun
framework et a sa propre suite de tests (pitch qui s'effondre, silence à
l'arrêt, redémarrage, rattrapage, crossfade, vari-speed) :

```bash
cd Tests
g++ -std=c++17 -O2 -I../Source engine_test.cpp -o engine_test
./engine_test
```

`Tests/demo_render.cpp` génère une démo audio de l'effet sur une boucle
synthétisée (voir `TapeBrake-demo.wav`).

## Personnaliser

Le nom de société (« Leon Audio »), le bundle ID et les codes plugin
(`Leon` / `TpBk`) sont des placeholders dans `CMakeLists.txt`, à changer
avant toute distribution — après publication, les codes ne doivent plus
bouger, sinon les anciens projets Ableton ne retrouveront pas le plugin.

## Limites connues (v1)

- Pas de suréchantillonnage : à très haute vitesse (>150 %) un peu
  d'aliasing est possible, adouci par le paramètre Sombre.
- Vitesse > 100 % en continu finit par rattraper le direct : c'est un
  effet temporaire, pas un mode permanent (physique du buffer).
- Le déclenchement STOP est précis au bloc audio près (imperceptible en
  pratique, quelques ms).
