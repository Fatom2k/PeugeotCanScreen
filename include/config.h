#pragma once

// ============================================================
// Peugeot 307 CC CAN Bus Dashboard - Configuration
// Hardware: LilyGO TTGO T-Display (ESP32)
// Transceiver: NXP TJA1051 (module violet) — logique 3.3V compatible
// ============================================================

// --- CAN Bus (TWAI) GPIO pins ---
// Connecté au TJA1051 : CTX → GPIO26, CRX → GPIO27
#define CAN_TX_PIN      GPIO_NUM_26
#define CAN_RX_PIN      GPIO_NUM_27

// Broche S du TJA1051 : HIGH = Silent mode (listen-only matériel)
// Relier à GPIO25 ou directement au +3.3V de la carte.
// Si câblé sur +3.3V fixe, mettre CAN_SILENT_PIN à -1.
#define CAN_SILENT_PIN  GPIO_NUM_25   // -1 si câblé directement sur 3.3V

// CAN Bus speed: Peugeot 307 Comfort/Body CAN = 125 kbps
#define CAN_SPEED       TWAI_TIMING_CONFIG_125KBITS()

// --- Display ---
#define DISPLAY_ROTATION    1       // Landscape
#define BACKLIGHT_PWM_CHAN  0
#define BACKLIGHT_FREQ      5000
#define BACKLIGHT_RES       8
#define BACKLIGHT_DUTY      200     // 0-255

// --- UI Refresh rates (ms) ---
#define DISPLAY_REFRESH_MS      250
#define ALERT_DISPLAY_MS        5000    // How long an alert stays on screen

// --- Temperature ---
// PSA raw temp formula: (raw / 2) - 40 = degrees Celsius
#define TEMP_RAW_OFFSET     40
#define TEMP_RAW_DIVISOR    2

// --- Fuel consumption ---
// Raw value unit depends on frame; scaled to L/100km
#define FUEL_INSTANT_SCALE  0.1f    // Adjust after calibration on real car

// ============================================================
// PSA / Peugeot 307 CAN IDs (Comfort CAN, 125 kbps)
// Source: community reverse-engineering (OpenGarage, OVMS forums)
// ============================================================

// BSI heartbeat / general status
#define CAN_ID_BSI_STATUS       0x036

// Date & Time broadcast by BSI
// Byte 0: Hours  (BCD or raw)
// Byte 1: Minutes
// Byte 2: Seconds
// Byte 3: Day
// Byte 4: Month
// Byte 5: Year (offset from 2000)
#define CAN_ID_DATETIME         0x0F6

// Outside air temperature
// Byte 0: Raw value  => T(°C) = (raw / 2) - 40
#define CAN_ID_TEMPERATURE      0x0E6

// Trip computer / fuel consumption
// Byte 0-1: Instant consumption (raw, L/100km * 10)
// Byte 2-3: Average consumption (raw, L/100km * 10)
// Byte 4-5: Range (km)
#define CAN_ID_TRIP_COMPUTER    0x1A8

// Dashboard display messages / warnings (text codes)
#define CAN_ID_DASHBOARD_MSG    0x128

// BSI warning / alert flags
// Multiple bytes, each bit = specific alert
#define CAN_ID_ALERTS_1         0x276
#define CAN_ID_ALERTS_2         0x2A1

// Engine RPM + vehicle speed (from engine CAN, may need 500kbps bus)
// Byte 0-1: RPM (raw / 8)
// Byte 2-3: Speed (raw / 100, km/h)
#define CAN_ID_ENGINE           0x0D0

// Fuel level
// Byte 0: Raw (0-255) => percentage
#define CAN_ID_FUEL_LEVEL       0x221

// ============================================================
// Alert bit definitions for CAN_ID_ALERTS_1 (0x276)
// ============================================================
#define ALERT_OIL_PRESSURE      (1 << 0)    // Byte 0, bit 0
#define ALERT_COOLANT_TEMP      (1 << 1)
#define ALERT_BATTERY           (1 << 2)
#define ALERT_DOOR_OPEN         (1 << 3)
#define ALERT_SEATBELT          (1 << 4)
#define ALERT_SERVICE           (1 << 5)
#define ALERT_ABS               (1 << 6)
#define ALERT_ESP               (1 << 7)
