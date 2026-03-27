#pragma once

#include <Arduino.h>
#include <TFT_eSPI.h>
#include "peugeot_307_can.h"
#include "config.h"

// Screen pages
enum class Page {
    MAIN,       // Consumption + temperature + clock
    ALERTS,     // Active alerts / info messages
};

class DisplayManager {
public:
    DisplayManager();

    void begin();

    // Render current data on screen
    void update(const VehicleData& data);

    // Force switch to alert page for ALERT_DISPLAY_MS, then back
    void showAlerts(const VehicleData& data);

    // Toggle page manually (e.g. from button)
    void nextPage();

private:
    TFT_eSPI _tft;
    TFT_eSprite _sprite;    // Double-buffer to avoid flicker

    Page    _currentPage;
    uint32_t _alertTimeout;     // millis() when to return to MAIN
    bool    _inAlertPage;

    void _drawMain(const VehicleData& data);
    void _drawAlerts(const VehicleData& data);

    // Drawing helpers
    void _drawClock(const VehicleData& data, int x, int y);
    void _drawTemperature(const VehicleData& data, int x, int y);
    void _drawConsumption(const VehicleData& data, int x, int y);
    void _drawFuelBar(uint8_t percent, int x, int y, int w, int h);

    uint16_t _tempColor(float temp);
};
