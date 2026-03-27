#include "display_manager.h"

// TFT_eSPI color helpers (RGB565)
#define C_BLACK     TFT_BLACK
#define C_WHITE     TFT_WHITE
#define C_GRAY      0x4208
#define C_DARK      0x18C3
#define C_YELLOW    TFT_YELLOW
#define C_RED       TFT_RED
#define C_GREEN     TFT_GREEN
#define C_CYAN      TFT_CYAN
#define C_ORANGE    0xFD20
#define C_BLUE      TFT_BLUE

// Screen dimensions for LilyGO T-Display in landscape
#define SCR_W   240
#define SCR_H   135

DisplayManager::DisplayManager()
    : _tft(), _sprite(&_tft),
      _currentPage(Page::MAIN),
      _alertTimeout(0), _inAlertPage(false)
{}

void DisplayManager::begin() {
    _tft.init();
    _tft.setRotation(DISPLAY_ROTATION);
    _tft.fillScreen(C_BLACK);

    // Backlight
    ledcSetup(BACKLIGHT_PWM_CHAN, BACKLIGHT_FREQ, BACKLIGHT_RES);
    ledcAttachPin(TFT_BL, BACKLIGHT_PWM_CHAN);
    ledcWrite(BACKLIGHT_PWM_CHAN, BACKLIGHT_DUTY);

    // Create full-screen sprite for double-buffering
    _sprite.createSprite(SCR_W, SCR_H);
    _sprite.setColorDepth(16);

    // Splash screen
    _tft.fillScreen(C_DARK);
    _tft.setTextColor(C_WHITE);
    _tft.setTextSize(1);
    _tft.setFreeFont(&FreeSansBold12pt7b);
    _tft.drawString("Peugeot 307 CC", 30, 45);
    _tft.setFreeFont(&FreeSans9pt7b);
    _tft.drawString("CAN Bus Dashboard", 45, 75);
    delay(1500);
}

void DisplayManager::update(const VehicleData& data) {
    // Auto-return from alert page after timeout
    if (_inAlertPage && millis() > _alertTimeout) {
        _inAlertPage = false;
        _currentPage = Page::MAIN;
    }

    switch (_currentPage) {
        case Page::MAIN:   _drawMain(data);   break;
        case Page::ALERTS: _drawAlerts(data); break;
    }
}

void DisplayManager::showAlerts(const VehicleData& data) {
    _currentPage  = Page::ALERTS;
    _inAlertPage  = true;
    _alertTimeout = millis() + ALERT_DISPLAY_MS;
    _drawAlerts(data);
}

void DisplayManager::nextPage() {
    _inAlertPage = false;
    _currentPage = (_currentPage == Page::MAIN) ? Page::ALERTS : Page::MAIN;
}

// ============================================================
// Main page layout
//
//  +------------------------------------------+
//  |  HH:MM:SS      DD/MM/YYYY                |
//  |------------------------------------------|
//  |  Inst: XX.X L/100    Moy: XX.X L/100     |
//  |  Autonomie: XXXX km                       |
//  |------------------------------------------|
//  |  EXT: XX.X°C      [fuel bar XXXX%]       |
//  +------------------------------------------+
// ============================================================

void DisplayManager::_drawMain(const VehicleData& data) {
    _sprite.fillSprite(C_BLACK);

    // --- Header bar ---
    _sprite.fillRect(0, 0, SCR_W, 30, C_DARK);

    _drawClock(data, 4, 6);

    // Date (right-aligned)
    if (data.dateTimeValid) {
        char dateBuf[16];
        snprintf(dateBuf, sizeof(dateBuf), "%02d/%02d/%04d",
                 data.day, data.month, data.year);
        _sprite.setFreeFont(&FreeSans9pt7b);
        _sprite.setTextColor(C_GRAY, C_DARK);
        _sprite.drawString(dateBuf, 120, 8);
    }

    // --- Separator ---
    _sprite.drawFastHLine(0, 31, SCR_W, C_GRAY);

    // --- Fuel consumption ---
    _drawConsumption(data, 4, 38);

    // --- Separator ---
    _sprite.drawFastHLine(0, 90, SCR_W, C_GRAY);

    // --- Temperature + fuel bar ---
    _drawTemperature(data, 4, 97);

    if (data.fuelValid) {
        _drawFuelBar(data.fuelLevelPercent, 110, 96, 124, 30);
    }

    // --- Alerts badge (top right corner) ---
    if (data.alertCount > 0) {
        _sprite.fillCircle(228, 8, 8, C_RED);
        _sprite.setTextFont(2);
        _sprite.setTextColor(C_WHITE, C_RED);
        char n[3];
        snprintf(n, sizeof(n), "%d", data.alertCount);
        _sprite.drawString(n, 224, 2);
    }

    _sprite.pushSprite(0, 0);
}

// ============================================================
// Alert page — list of active alerts
// ============================================================
void DisplayManager::_drawAlerts(const VehicleData& data) {
    _sprite.fillSprite(C_BLACK);

    // Header
    _sprite.fillRect(0, 0, SCR_W, 22, C_RED);
    _sprite.setFreeFont(&FreeSans9pt7b);
    _sprite.setTextColor(C_WHITE, C_RED);
    _sprite.drawString("ALERTES / INFOS", 50, 4);

    if (data.alertCount == 0) {
        _sprite.setTextColor(C_GREEN, C_BLACK);
        _sprite.setFreeFont(&FreeSans9pt7b);
        _sprite.drawString("Aucune alerte", 55, 55);
    } else {
        _sprite.setFreeFont(nullptr);
        _sprite.setTextFont(2);
        _sprite.setTextColor(C_YELLOW, C_BLACK);

        int maxShow = min(data.alertCount, 5);
        for (int i = 0; i < maxShow; i++) {
            _sprite.drawString(data.alerts[i], 8, 26 + i * 20);
        }
        if (data.alertCount > 5) {
            _sprite.setTextColor(C_GRAY, C_BLACK);
            char more[20];
            snprintf(more, sizeof(more), "... +%d autres", data.alertCount - 5);
            _sprite.drawString(more, 8, 126);
        }
    }

    _sprite.pushSprite(0, 0);
}

// ============================================================
// Sub-draw helpers
// ============================================================

void DisplayManager::_drawClock(const VehicleData& data, int x, int y) {
    _sprite.setFreeFont(&FreeSansBold12pt7b);
    _sprite.setTextColor(C_WHITE, C_DARK);

    if (data.dateTimeValid) {
        char buf[10];
        snprintf(buf, sizeof(buf), "%02d:%02d:%02d",
                 data.hours, data.minutes, data.seconds);
        _sprite.drawString(buf, x, y);
    } else {
        _sprite.setTextColor(C_GRAY, C_DARK);
        _sprite.drawString("--:--:--", x, y);
    }
}

void DisplayManager::_drawTemperature(const VehicleData& data, int x, int y) {
    _sprite.setFreeFont(&FreeSansBold12pt7b);

    if (data.tempValid) {
        char buf[12];
        snprintf(buf, sizeof(buf), "%.1f%cC", data.outsideTemp, '\xF8'); // °
        _sprite.setTextColor(_tempColor(data.outsideTemp), C_BLACK);
        _sprite.drawString("EXT:", x, y);
        _sprite.setTextColor(C_WHITE, C_BLACK);
        _sprite.drawString(buf, x + 40, y);
    } else {
        _sprite.setTextColor(C_GRAY, C_BLACK);
        _sprite.drawString("EXT: --.-°C", x, y);
    }
}

void DisplayManager::_drawConsumption(const VehicleData& data, int x, int y) {
    _sprite.setFreeFont(&FreeSans9pt7b);

    if (data.fuelValid) {
        char buf[32];

        // Instant consumption
        _sprite.setTextColor(C_GRAY, C_BLACK);
        _sprite.drawString("Inst:", x, y);
        snprintf(buf, sizeof(buf), "%.1f L/100", data.instantConsumption);
        _sprite.setTextColor(C_CYAN, C_BLACK);
        _sprite.drawString(buf, x + 40, y);

        // Average consumption
        _sprite.setTextColor(C_GRAY, C_BLACK);
        _sprite.drawString("Moy:", x, y + 22);
        snprintf(buf, sizeof(buf), "%.1f L/100", data.averageConsumption);
        _sprite.setTextColor(C_WHITE, C_BLACK);
        _sprite.drawString(buf, x + 40, y + 22);

        // Range
        _sprite.setTextColor(C_GRAY, C_BLACK);
        _sprite.drawString("Autonomie:", x, y + 44);
        snprintf(buf, sizeof(buf), "%d km", data.range);
        _sprite.setTextColor(
            data.range < 50 ? C_RED : (data.range < 100 ? C_ORANGE : C_GREEN),
            C_BLACK);
        _sprite.drawString(buf, x + 80, y + 44);
    } else {
        _sprite.setTextColor(C_GRAY, C_BLACK);
        _sprite.drawString("Consommation: --.- L/100", x, y);
        _sprite.drawString("Autonomie: --- km", x, y + 22);
    }
}

void DisplayManager::_drawFuelBar(uint8_t percent, int x, int y, int w, int h) {
    // Background
    _sprite.drawRect(x, y, w, h, C_GRAY);
    _sprite.fillRect(x + 1, y + 1, w - 2, h - 2, C_DARK);

    // Fill
    int fillW = ((w - 4) * percent) / 100;
    uint16_t color = percent < 15 ? C_RED : (percent < 30 ? C_ORANGE : C_GREEN);
    if (fillW > 0) {
        _sprite.fillRect(x + 2, y + 2, fillW, h - 4, color);
    }

    // Label
    _sprite.setFreeFont(nullptr);
    _sprite.setTextFont(2);
    _sprite.setTextColor(C_WHITE, C_DARK);
    char buf[8];
    snprintf(buf, sizeof(buf), "%d%%", percent);
    _sprite.drawString(buf, x + w / 2 - 10, y + h / 2 - 6);
}

uint16_t DisplayManager::_tempColor(float temp) {
    if (temp <= 3.0f)  return C_CYAN;   // Risk of ice
    if (temp <= 15.0f) return C_WHITE;
    if (temp <= 30.0f) return C_YELLOW;
    return C_ORANGE;
}
