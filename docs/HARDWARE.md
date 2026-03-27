# Documentation matériel — Peugeot 307 CC CAN Dashboard

## Pourquoi un transceiver externe ?

L'ESP32 intègre un contrôleur CAN matériel appelé **TWAI** (Two-Wire Automotive Interface),
mais il ne produit que des signaux logiques numériques (0/3.3V).

Le bus CAN dans la voiture est un bus **différentiel** (CAN-H / CAN-L) avec des tensions
entre 1.5V et 3.5V et une terminaison 120Ω. Le transceiver fait la conversion :

```
ESP32 (logique 3.3V)  ←→  Transceiver  ←→  Bus CAN voiture (différentiel)
```

---

## Comparatif des deux modules disponibles

| Critère | TJA1050 (bleu) | TJA1051 (violet) |
|---|---|---|
| Fabricant | NXP | NXP |
| Alimentation VCC | **5V obligatoire** | **5V obligatoire** |
| Niveaux logique I/O | **5V** ❌ | **3.3V compatible** ✅ |
| Compatible ESP32 direct | **Non** — risque de dommage | **Oui** |
| Broche Silent mode | Non | **Oui (S)** |
| Mode listen-only hardware | Non | **Oui (S = HIGH)** |
| Débit max | 1 Mbit/s | 1 Mbit/s |

### TJA1050 — Pourquoi c'est problématique avec l'ESP32

- La broche **TX** attend du **5V** en entrée (seuil ≥ 3.5V = 0.7 × 5V)
  → Les 3.3V de l'ESP32 sont en limite, le comportement est **imprévisible**
- La broche **RX** sort du **5V** vers l'ESP32
  → Les GPIO de l'ESP32 **ne tolèrent que 3.3V max** — risque de destruction

> ⚠️ Ne pas utiliser le TJA1050 directement avec l'ESP32 sans level-shifter bidirectionnel (ex: BSS138 ou module TXS0102).

### TJA1051 — Le bon choix ici ✅

- I/O logiques compatibles 3.3V → branchement direct sur l'ESP32
- Broche `S` (Silent) : mise à **3.3V** = le module ne peut **physiquement pas émettre**
  sur le bus, même en cas de bug logiciel → sécurité maximale pour la voiture
- Alimenté en 5V (depuis le 5V USB ou régulateur OBD2)

---

## Pinout TJA1051 (module violet)

```
┌─────────────────┐
│  VCC  ○         │  ← +5V
│  GND  ○         │  ← Masse
│  CTX  ○         │  ← GPIO26 ESP32 (CAN TX)
│  CRX  ○         │  → GPIO27 ESP32 (CAN RX)
│  CANH ○         │  ↔ CAN-H voiture
│  CANL ○         │  ↔ CAN-L voiture
│  S    ○         │  ← +3.3V (listen-only) ou GND (normal)
│  NC   ○         │  — Non connecté
└─────────────────┘
```

**Broche S — Silent mode :**

| S | Mode | Comportement |
|---|---|---|
| GND (LOW) | Normal | Peut émettre ET recevoir |
| +3.3V (HIGH) | Silent | **Réception uniquement** — aucune émission possible |

→ Pour ce projet, relier `S` au **+3.3V** de l'ESP32 pour garantir un mode passif.

---

## Pinout TJA1050 (module bleu) — Pour référence

```
┌──── CANH  CANL ────┐   ← Bus voiture
│                    │
│      TJA1050       │
│                    │
└── VCC  TX  RX  GND ┘
         ↑   ↓
        5V!  5V!  ← Incompatible ESP32 sans level-shifter
```

Si vous souhaitez quand même utiliser le TJA1050 (non recommandé) :
1. Ajouter un diviseur de tension sur RX : `RX_tja → 10kΩ → ESP32, 20kΩ → GND`
2. Ajouter un level-shifter 3.3V→5V sur TX

---

## Câblage complet TJA1051 + LilyGO T-Display

```
LilyGO TTGO T-Display          TJA1051 (violet)          Bus CAN voiture
─────────────────────          ────────────────          ───────────────
3.3V  ────────────────────────── VCC (si module 3.3V)

5V  ──────────────────────────── VCC (si module 5V) ← selon le module
GND ──────────────────────────── GND
GPIO26 (TX) ──────────────────── CTX
GPIO27 (RX) ◄──────────────────  CRX
3.3V  ────────────────────────── S   (listen-only hardware)
                                 CANH ─────────────────── CAN-H 125k
                                 CANL ─────────────────── CAN-L 125k
                                 NC   ─── (non connecté)
```

> Le module violet TJA1051 sur la photo a un régulateur 3.3V interne (le composant "47" visible).
> Vérifier le marquage : s'il s'agit d'un **TJA1051T/3**, le VCC accepte 3.3V directement.
> Sinon, alimenter en 5V via USB ou régulateur depuis OBD2 pin 16.

---

## Accès au bus CAN confort 125 kbps dans la 307 CC

Le bus **confort** (BSI, tableau de bord, clim, radio) tourne à **125 kbps**.

### Option 1 — Connecteur OBD2 (le plus simple)

Tester d'abord : certains 307 exposent le bus confort sur l'OBD2.

| Pin OBD2 | Signal | Remarque |
|---|---|---|
| 16 | +12V | Alimentation |
| 4 | Masse châssis | |
| 5 | Masse signal | |
| 6 | CAN-H | Souvent le bus moteur 500k |
| 14 | CAN-L | Souvent le bus moteur 500k |

→ Brancher le transceiver sur 6/14, configurer 125 kbps dans le code,
  et vérifier si des trames apparaissent sur le moniteur série.

### Option 2 — Connecteur BSI (garanti bus confort)

Le BSI (Boîtier de Servitude Intelligent) est situé sous la planche de bord
côté conducteur. Son connecteur multibroches expose directement le bus confort.

Identifier le connecteur à l'aide du schéma électrique du 307 :
- Fil **Marron/Blanc** → CAN-H confort
- Fil **Marron/Jaune** → CAN-L confort

> ⚠️ Ne jamais couper les fils — utiliser une pince de dérivation (pince "vampire")
> ou sertir une dérivation.

### Option 3 — Derrière l'autoradio

Le connecteur ISO de l'autoradio comporte souvent CAN-H/CAN-L
(broche 1 et 2 du connecteur bus sur certains 307 avec RT4/RT5).

---

## Vérification au démarrage

Avec le projet flashé et le moniteur série ouvert (115200 baud) :

```
[BOOT] Peugeot 307 CC CAN Dashboard
[CAN] Bus started at 125 kbps (listen-only)
[BOOT] Ready
```

Si des trames arrivent, décommenter le bloc `[RAW]` dans `src/main.cpp`
pour afficher tous les IDs reçus et vérifier qu'on est bien sur le bon bus.

Exemple de sortie attendue :
```
[RAW] ID=0x036 len=8 data=01 23 45 67 89 AB CD EF
[RAW] ID=0x0F6 len=8 data=08 2A 0F 1B 03 19 00 00   ← Heure + date
[RAW] ID=0x0E6 len=8 data=94 00 00 00 00 00 00 00   ← Temp: (0x94/2)-40 = 34°C
```

Si rien n'arrive → mauvais bus (essayer 500 kbps ou autre accès physique).
