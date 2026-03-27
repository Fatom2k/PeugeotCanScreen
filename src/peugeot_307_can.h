#pragma once

#include <Arduino.h>
#include "config.h"

// ============================================================
// Decoded vehicle data from CAN bus
// ============================================================
struct VehicleData {
    // --- Temperature ---
    float outsideTemp;          // °C
    bool  tempValid;

    // --- Date / Time ---
    uint8_t hours;
    uint8_t minutes;
    uint8_t seconds;
    uint8_t day;
    uint8_t month;
    uint16_t year;
    bool dateTimeValid;

    // --- Fuel / Trip computer ---
    float instantConsumption;   // L/100km
    float averageConsumption;   // L/100km
    uint16_t range;             // km
    uint8_t  fuelLevelPercent;  // 0-100
    bool fuelValid;

    // --- Alerts ---
    // Each entry: short string message, shown on screen
    static const int MAX_ALERTS = 8;
    char alerts[MAX_ALERTS][24];
    int  alertCount;

    // --- Engine (optional, 500kbps bus) ---
    uint16_t rpm;
    float    speed;             // km/h
    bool     engineValid;
};

// ============================================================
// PSA CAN frame decoder for Peugeot 307 CC (2007)
// ============================================================
class Peugeot307Can {
public:
    Peugeot307Can();

    // Feed a raw CAN frame; returns true if the frame was recognised
    bool processFrame(uint32_t id, const uint8_t* data, uint8_t len);

    // Access decoded data
    const VehicleData& data() const { return _data; }

    // Clear alert list
    void clearAlerts();

private:
    VehicleData _data;

    void _decodeDateTime(const uint8_t* d, uint8_t len);
    void _decodeTemperature(const uint8_t* d, uint8_t len);
    void _decodeTripComputer(const uint8_t* d, uint8_t len);
    void _decodeFuelLevel(const uint8_t* d, uint8_t len);
    void _decodeAlerts1(const uint8_t* d, uint8_t len);
    void _decodeAlerts2(const uint8_t* d, uint8_t len);
    void _decodeDashboardMsg(const uint8_t* d, uint8_t len);
    void _decodeEngine(const uint8_t* d, uint8_t len);

    void _addAlert(const char* msg);
};
