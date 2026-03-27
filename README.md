# Peugeot 307 CC CAN Bus Dashboard

Affichage d'informations temps réel depuis le CAN bus confort de la Peugeot 307 CC (2007), sur un ESP32 LilyGO TTGO T-Display.

## Matériel requis

| Composant | Description |
|-----------|-------------|
| LilyGO TTGO T-Display | ESP32 + écran ST7789 1.14" (240×135) intégré |
| SN65HVD230 (ou MCP2551) | Transceiver CAN bus 3.3V |
| Câbles OBD2 / CAN | Accès au bus confort de la voiture |

## Câblage

### ESP32 → Transceiver CAN (SN65HVD230)

```
ESP32 GPIO26 (TX)  →  CTX  du SN65HVD230
ESP32 GPIO27 (RX)  →  CRX  du SN65HVD230
ESP32 3.3V         →  VCC
ESP32 GND          →  GND
SN65HVD230 CANH    →  Fil CAN-H de la voiture
SN65HVD230 CANL    →  Fil CAN-L de la voiture
```

### Accès au CAN bus dans la 307 CC

Le bus confort (125 kbps) est accessible depuis le connecteur OBD2 :
- **PIN 6** : CAN-H
- **PIN 14** : CAN-L

> ⚠️ Le mode **LISTEN_ONLY** est activé par défaut : l'ESP32 n'émet rien sur le bus, ce qui est sûr pour le véhicule.

## Boutons (LilyGO T-Display)

| Bouton | Fonction |
|--------|----------|
| Bouton haut (GPIO35) | Changer de page (Principal / Alertes) |
| Bouton bas (GPIO0)   | Effacer les alertes |

## Pages d'affichage

### Page principale
```
+---------------------------------------------+
|  08:42:15          27/03/2026               |
|---------------------------------------------|
|  Inst: 7.2 L/100     Moy: 6.8 L/100        |
|  Autonomie: 312 km                          |
|---------------------------------------------|
|  EXT: 14.5°C         [====------] 42%       |
+---------------------------------------------+
```

### Page alertes
Affiche jusqu'à 5 alertes actives avec retour automatique à la page principale après 5 secondes.

## IDs CAN bus utilisés (Bus Confort 125 kbps)

| ID    | Contenu                        | Période |
|-------|--------------------------------|---------|
| 0x0F6 | Date et heure (BSI)            | 1000 ms |
| 0x0E6 | Température extérieure (BSI)   | 1000 ms |
| 0x1A8 | Ordinateur de bord (conso/auto)| 500 ms  |
| 0x221 | Niveau carburant               | 1000 ms |
| 0x276 | Alertes / avertissements 1     | 100 ms  |
| 0x2A1 | Alertes / avertissements 2     | 100 ms  |
| 0x128 | Messages tableau de bord       | event   |
| 0x0D0 | Régime moteur / vitesse        | 20 ms   |

> ℹ️ Les IDs sont issus de la rétro-ingénierie communautaire du CAN bus PSA. Il peut y avoir des variations selon les équipements de la voiture. Utilisez le mode debug (commentaires dans `main.cpp`) pour vérifier les trames de votre véhicule.

## Compilation

```bash
# Installer PlatformIO CLI
pip install platformio

# Compiler
pio run

# Flasher
pio run --target upload

# Moniteur série
pio device monitor
```

## Ajustements possibles

- **`include/config.h`** : modifier les GPIO CAN, les IDs CAN, les seuils d'affichage
- **`src/peugeot_307_can.cpp`** : ajuster les formules de décodage si les valeurs semblent incorrectes
- **`src/display_manager.cpp`** : personnaliser l'interface graphique

## Debug — Découverte des trames

Pour identifier les trames propres à votre véhicule, décommentez le bloc `[RAW]` dans `src/main.cpp` et observez le moniteur série pendant le démarrage, la conduite, etc.

## Avertissement

Ce projet est à titre éducatif. Ne modifiez jamais les ECU de la voiture. Le mode lecture seule (LISTEN_ONLY) garantit qu'aucune trame n'est émise sur le bus.
