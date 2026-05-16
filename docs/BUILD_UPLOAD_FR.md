# Build & Upload ESP32 (Workspace local)

Ce workspace est prepare pour compiler et uploader via `arduino-cli` avec des scripts PowerShell.

Par defaut, les scripts activent le profil `ESP32_WROOM32_OLED_SSD1306` (ESP32 DevKit V1 / WROOM-32 avec I2C sur GPIO21/GPIO22).

## Interface OLED SSD1306 128x64

Le firmware inclut une UI complete pour ecran OLED SSD1306:

### Configuration du Joystick

Les pins du joystick sont configurables dans `esp32_marauder/configs.h`:

```cpp
#define JOYSTICK_UP_PIN    32   // Joystick UP
#define JOYSTICK_DOWN_PIN  33   // Joystick DOWN  
#define JOYSTICK_LEFT_PIN  25   // Joystick LEFT
#define JOYSTICK_RIGHT_PIN 26   // Joystick RIGHT
#define JOYSTICK_SEL_PIN   27   // Joystick CENTER/SELECT

#define JOYSTICK_ACTIVE_LOW true  // true si les boutons connectent a GND
```

**Cablage typique d'un joystick 5 directions:**
- VCC -> 3.3V
- GND -> GND
- UP -> GPIO32
- DOWN -> GPIO33
- LEFT -> GPIO25
- RIGHT -> GPIO26
- CENTER/SW -> GPIO27

> Note: Mettez `-1` pour desactiver une direction si votre joystick n'a pas toutes les directions.

### Navigation

**Via joystick:**
- UP = Monter dans le menu
- DOWN = Descendre dans le menu
- RIGHT ou CENTER = Selectionner / Confirmer
- LEFT = Retour au menu precedent
- CENTER (appui long >1.5s) = Stopper scan en cours

**Via port serie (115200 bauds):**
- `u` = Haut
- `d` = Bas  
- `r` ou `s` ou `Entree` = Selectionner
- `l` ou `b` ou `Echap` = Retour
- `x` = Stopper le scan en cours
- `m` = Afficher menu principal

### Fonctionnalites disponibles

**WiFi:**
- Sniffers: Probe, Beacon, Deauth, Raw, Pwnagotchi, EAPOL/PMKID
- Attacks: Beacon Spam, Rick Roll, Random Spam, Deauth Flood
- Scan APs/Stations

**Bluetooth:**
- BT Scan All
- Skimmer Scan
- BLE Spam

**Device:**
- Device Info
- SD Info
- GPS Status
- Reboot

## 1) Installation outillage (une seule fois)

Depuis la racine du repo:

```powershell
Set-Location "C:\Users\bbassi\IdeaProjects\ESP32Marauder"
.\scripts\setup-arduino-cli.ps1
```

## 2) Compiler

```powershell
Set-Location "C:\Users\bbassi\IdeaProjects\ESP32Marauder"
.\scripts\compile-esp32.ps1
```

Option carte specifique (exemple LOLIN D32):

```powershell
.\scripts\compile-esp32.ps1 -Fqbn "esp32:esp32:lolin_d32"
```

Option define materiel (si besoin de changer la cible compile-time):

```powershell
.\scripts\compile-esp32.ps1 -BoardTargetDefine "GENERIC_ESP32"
```

## 3) Trouver le port serie

```powershell
Set-Location "C:\Users\bbassi\IdeaProjects\ESP32Marauder"
.\scripts\list-ports.ps1
```

## 4) Uploader

```powershell
Set-Location "C:\Users\bbassi\IdeaProjects\ESP32Marauder"
.\scripts\upload-esp32.ps1 -Port COM5
```

Option carte specifique:

```powershell
.\scripts\upload-esp32.ps1 -Port COM5 -Fqbn "esp32:esp32:lolin_d32"
```

Option define materiel:

```powershell
.\scripts\upload-esp32.ps1 -Port COM5 -BoardTargetDefine "GENERIC_ESP32"
```

## Notes

- Le code source principal compile depuis `esp32_marauder`.
- Les librairies locales sont prises depuis `libraries` et `esp32_marauder/libraries`.
- Si ton ESP32 n'est pas en mode flash auto, maintiens BOOT pendant l'upload.
- Le firmware Marauder est concu autour de l'UI TFT; ce profil force une execution stable type "headless" (CLI/Serial). L'I2C OLED est initialise sur GPIO21/22.

