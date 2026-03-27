#include <Arduino.h>
#include "config.h"
#include "can_handler.h"
#include "peugeot_307_can.h"
#include "display_manager.h"

// ============================================================
// Peugeot 307 CC CAN Bus Dashboard
// Hardware: LilyGO TTGO T-Display (ESP32 + ST7789)
// CAN bus: Comfort/Body CAN, 125 kbps
// ============================================================

CanHandler      canBus;
Peugeot307Can   decoder;
DisplayManager  display;

// Button pins on LilyGO T-Display
#define BTN_TOP     35   // GPIO35 = top button
#define BTN_BOTTOM  0    // GPIO0  = bottom button

uint32_t lastDisplayUpdate  = 0;
uint32_t lastAlertClear     = 0;
bool     prevAlertCount     = 0;

void onCanFrame(uint32_t id, const uint8_t* data, uint8_t len) {
    decoder.processFrame(id, data, len);

    // Debug: print unknown frames to serial
    // Uncomment to log raw frames while reverse-engineering your car:
    /*
    if (id == CAN_ID_DATETIME || id == CAN_ID_TEMPERATURE ||
        id == CAN_ID_TRIP_COMPUTER || id == CAN_ID_ALERTS_1) return;
    Serial.printf("[RAW] ID=0x%03X len=%d data=", id, len);
    for (int i = 0; i < len; i++) Serial.printf("%02X ", data[i]);
    Serial.println();
    */
}

void setup() {
    Serial.begin(115200);
    Serial.println("[BOOT] Peugeot 307 CC CAN Dashboard");

    // Buttons
    pinMode(BTN_TOP,    INPUT_PULLUP);
    pinMode(BTN_BOTTOM, INPUT_PULLUP);

    display.begin();

    if (!canBus.begin()) {
        Serial.println("[ERROR] CAN bus init failed — check wiring");
        // Show error on screen
        // (display already initialised, just print a warning)
    }

    canBus.onFrame(onCanFrame);

    Serial.println("[BOOT] Ready");
}

void loop() {
    canBus.update();

    // Top button: switch page
    static bool lastBtnTop = HIGH;
    bool btnTop = digitalRead(BTN_TOP);
    if (btnTop == LOW && lastBtnTop == HIGH) {
        display.nextPage();
        delay(50); // debounce
    }
    lastBtnTop = btnTop;

    // Bottom button: clear alerts
    static bool lastBtnBot = HIGH;
    bool btnBot = digitalRead(BTN_BOTTOM);
    if (btnBot == LOW && lastBtnBot == HIGH) {
        decoder.clearAlerts();
        delay(50);
    }
    lastBtnBot = btnBot;

    // Refresh display at configured rate
    uint32_t now = millis();
    if (now - lastDisplayUpdate >= DISPLAY_REFRESH_MS) {
        lastDisplayUpdate = now;

        const VehicleData& data = decoder.data();

        // Auto-switch to alert page when new alerts appear
        if (data.alertCount > 0 && data.alertCount != prevAlertCount) {
            display.showAlerts(data);
        } else {
            display.update(data);
        }
        prevAlertCount = data.alertCount;

        // Clear resolved alerts every 30s
        if (now - lastAlertClear > 30000) {
            lastAlertClear = now;
            decoder.clearAlerts();
        }
    }
}
