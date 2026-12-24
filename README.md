# esp32-wall-E-chilibasket

Contrôle et animation d’un Wall-E avec un récepteur ExpressLRS, un ESP32, un L298P et un PCA9685.

## Fonctionnement

- Liaison récepteur → ESP32 : UART CRSF, 115200 bauds, 8N1, non inversé.
- Les moteurs ne fonctionnent que lorsque le canal 5 reste actif pendant 500 ms.
- Perte de trames CRSF pendant plus de 500 ms : moteurs arrêtés, animations arrêtées et servos ramenés au neutre.
- Le pilotage manuel est prioritaire sur chaque axe de servo.
- Les animations sont des séquences one-shot non bloquantes.
- Mode idle : après **25 s** sans entrée manuelle, une des six variantes gestuelles de **3 s** est lancée au hasard ; les suivantes après **30 à 45 s**.
- Les six variantes idle sont : curieux, heureux, triste, inclinaison de tête, balayage des yeux et geste de bras. Elles sont silencieuses et ne commandent pas les moteurs.
- Toute entrée manuelle annule le mode idle et réinitialise le délai de 25 s.
- L’armement active les moteurs ; les servos et animations restent disponibles lorsque la liaison CRSF est valide.

## Canaux CRSF

| Canal | Fonction |
|---|---|
| 1 | Moteur gauche |
| 2 | Moteur droit |
| 3 | Tête axe Z |
| 4 | Tête axe X |
| 5 | Armement |
| 6 | Bras gauche |
| 7 | Bras droit |
| 8 | Oeil gauche |
| 9 | Oeil droit |
| 10 | Animation initialisation |
| 11 | Animation curieux |
| 12 | Animation content |
| 13 | Animation étonné |
| 14 | Animation fatigué |
| 15 | Animation danse |
| 16 | Arrêt des animations |

Les interrupteurs d’animation sont détectés sur front montant. Le canal 16 arrête l’animation en cours.

## Connexions ESP32

| Fonction | GPIO ESP32 |
|---|---|
| RX UART récepteur ELRS | 16 |
| I2C SDA PCA9685 | 21 |
| I2C SCL PCA9685 | 22 |
| L298P moteur gauche PWM | 18 |
| L298P moteur gauche IN1/IN2 | 32 / 33 |
| L298P moteur droit PWM | 19 |
| L298P moteur droit IN1/IN2 | 27 / 23 |
| I2S BCLK | 26 |
| I2S WS/LRCK | 25 |
| I2S DOUT | 4 |

Retirer les cavaliers ENA/ENB du L298P pour piloter la vitesse en PWM.

## Servos PCA9685

| Servo | Canal PCA9685 |
|---|---|
| Bras gauche | 0 |
| Bras droit | 1 |
| Tête axe Z | 2 |
| Tête axe X | 3 |
| Oeil gauche | 4 |
| Oeil droit | 5 |

Les positions sont limitées par défaut à **950–2000 µs**, avec un neutre à **1500 µs**. La conversion est progressive et linéaire dans chaque sens ; comme 1500 µs n’est pas exactement le milieu de cette plage, les pentes négative et positive diffèrent légèrement. Adapter `servoConfigs` dans `src/main.cpp` selon la mécanique et le sens de montage des servos.

## Audio WAV mono

Déposer les fichiers suivants dans `data/sounds/` :

```text
data/sounds/00_init.wav
data/sounds/01_curious.wav
data/sounds/02_happy.wav
data/sounds/03_surprised.wav
data/sounds/04_tired.wav
data/sounds/05_dance.wav
```

Format attendu : WAV RIFF PCM non compressé, 16 bits, mono. La fréquence d’échantillonnage est lue dans chaque fichier. Les noms peuvent être modifiés dans `src/AnimationEngine.cpp`.

Les fichiers sont embarqués dans LittleFS depuis le dossier `data/`. Utiliser l’outil de téléversement LittleFS de l’environnement Arduino/PlatformIO pour copier `data/` vers la flash. En l’absence d’un fichier, l’animation reste fonctionnelle en silence.

Le code suppose un ampli I2S de type MAX98357 : BCLK sur GPIO26, LRCK sur GPIO25, DIN sur GPIO4 et LRCL relié à GND pour utiliser le canal gauche.

## Compilation et téléversement

```bash
pio run -t upload
pio device monitor
```
