#include "peugeot_307_can.h"
#include <string.h>

Peugeot307Can::Peugeot307Can() {
    memset(&_data, 0, sizeof(_data));
    _data.outsideTemp = -99.0f;
    _data.year = 2000;
}

bool Peugeot307Can::processFrame(uint32_t id, const uint8_t* data, uint8_t len) {
    switch (id) {
        case CAN_ID_DATETIME:
            _decodeDateTime(data, len);
            return true;
        case CAN_ID_TEMPERATURE:
            _decodeTemperature(data, len);
            return true;
        case CAN_ID_TRIP_COMPUTER:
            _decodeTripComputer(data, len);
            return true;
        case CAN_ID_FUEL_LEVEL:
            _decodeFuelLevel(data, len);
            return true;
        case CAN_ID_ALERTS_1:
            _decodeAlerts1(data, len);
            return true;
        case CAN_ID_ALERTS_2:
            _decodeAlerts2(data, len);
            return true;
        case CAN_ID_DASHBOARD_MSG:
            _decodeDashboardMsg(data, len);
            return true;
        case CAN_ID_ENGINE:
            _decodeEngine(data, len);
            return true;
        default:
            return false;
    }
}

void Peugeot307Can::clearAlerts() {
    _data.alertCount = 0;
}

// ============================================================
// Decoders
// ============================================================

void Peugeot307Can::_decodeDateTime(const uint8_t* d, uint8_t len) {
    // Frame 0x0F6 - 8 bytes
    // Byte 0: Hours (0-23)
    // Byte 1: Minutes (0-59)
    // Byte 2: Seconds (0-59)
    // Byte 3: Day (1-31)
    // Byte 4: Month (1-12)
    // Byte 5: Year - 2000 (e.g. 7 = 2007)
    if (len < 6) return;

    _data.hours   = d[0] & 0x1F;
    _data.minutes = d[1] & 0x3F;
    _data.seconds = d[2] & 0x3F;
    _data.day     = d[3] & 0x1F;
    _data.month   = d[4] & 0x0F;
    _data.year    = 2000 + (d[5] & 0x7F);

    // Basic sanity check
    if (_data.hours   <= 23 && _data.minutes <= 59 &&
        _data.seconds <= 59 && _data.day     >= 1  &&
        _data.day     <= 31 && _data.month   >= 1  &&
        _data.month   <= 12) {
        _data.dateTimeValid = true;
    }
}

void Peugeot307Can::_decodeTemperature(const uint8_t* d, uint8_t len) {
    // Frame 0x0E6
    // Byte 0: raw temperature
    // Formula: T(°C) = (raw / 2) - 40
    // Range: 0 => -40°C, 80 => 0°C, 160 => 40°C, 255 => 87.5°C
    if (len < 1) return;

    _data.outsideTemp = (d[0] / (float)TEMP_RAW_DIVISOR) - TEMP_RAW_OFFSET;
    _data.tempValid = true;
}

void Peugeot307Can::_decodeTripComputer(const uint8_t* d, uint8_t len) {
    // Frame 0x1A8 - 8 bytes
    // Byte 0-1: Instant fuel consumption (raw, unit: 0.1 L/100km)
    // Byte 2-3: Average fuel consumption (raw, unit: 0.1 L/100km)
    // Byte 4-5: Range in km
    if (len < 6) return;

    uint16_t rawInstant = ((uint16_t)d[0] << 8) | d[1];
    uint16_t rawAverage = ((uint16_t)d[2] << 8) | d[3];
    uint16_t rawRange   = ((uint16_t)d[4] << 8) | d[5];

    // 0xFFFF typically means "not available"
    if (rawInstant != 0xFFFF) {
        _data.instantConsumption = rawInstant * 0.1f;
        _data.fuelValid = true;
    }
    if (rawAverage != 0xFFFF) {
        _data.averageConsumption = rawAverage * 0.1f;
    }
    if (rawRange != 0xFFFF) {
        _data.range = rawRange;
    }
}

void Peugeot307Can::_decodeFuelLevel(const uint8_t* d, uint8_t len) {
    // Frame 0x221
    // Byte 0: Fuel level raw (0-255) mapped to 0-100%
    if (len < 1) return;
    _data.fuelLevelPercent = (uint8_t)((d[0] / 255.0f) * 100.0f);
    _data.fuelValid = true;
}

void Peugeot307Can::_decodeAlerts1(const uint8_t* d, uint8_t len) {
    // Frame 0x276 - alert bitfield
    if (len < 1) return;

    uint8_t byte0 = d[0];

    if (byte0 & ALERT_OIL_PRESSURE) _addAlert("Pression huile!");
    if (byte0 & ALERT_COOLANT_TEMP) _addAlert("Temp. liquide!");
    if (byte0 & ALERT_BATTERY)      _addAlert("Batterie faible");
    if (byte0 & ALERT_DOOR_OPEN)    _addAlert("Porte ouverte");
    if (byte0 & ALERT_SEATBELT)     _addAlert("Attache ceinture");
    if (byte0 & ALERT_SERVICE)      _addAlert("Entretien requis");
    if (byte0 & ALERT_ABS)          _addAlert("Defaut ABS");
    if (byte0 & ALERT_ESP)          _addAlert("Defaut ESP");
}

void Peugeot307Can::_decodeAlerts2(const uint8_t* d, uint8_t len) {
    // Frame 0x2A1 - additional alert flags
    if (len < 1) return;

    uint8_t byte0 = d[0];

    if (byte0 & 0x01) _addAlert("Niveau huile bas");
    if (byte0 & 0x02) _addAlert("Lave-glace bas");
    if (byte0 & 0x04) _addAlert("Liquide frein bas");
    if (byte0 & 0x08) _addAlert("Pneumatique");
    if (byte0 & 0x10) _addAlert("Airbag defaut");
}

void Peugeot307Can::_decodeDashboardMsg(const uint8_t* d, uint8_t len) {
    // Frame 0x128 - Dashboard display text codes
    // Byte 0: Message category
    // Byte 1: Message index
    // The BSI sends codes; we translate the most common ones.
    if (len < 2) return;

    uint8_t cat = d[0];
    uint8_t idx = d[1];

    // Only react to non-zero messages
    if (cat == 0 && idx == 0) return;

    char msg[24];
    // A simplified mapping - extend as needed based on your specific car
    switch ((cat << 8) | idx) {
        case 0x0101: _addAlert("Controle moteur"); break;
        case 0x0102: _addAlert("Anti-demarrage"); break;
        case 0x0201: _addAlert("Boite vitesses"); break;
        case 0x0301: _addAlert("Capote CC: alerte"); break;
        case 0x0401: _addAlert("Direction assist."); break;
        default:
            snprintf(msg, sizeof(msg), "Info: %02X/%02X", cat, idx);
            _addAlert(msg);
            break;
    }
}

void Peugeot307Can::_decodeEngine(const uint8_t* d, uint8_t len) {
    // Frame 0x0D0 - engine data (may need 500kbps engine CAN)
    // Byte 0-1: RPM = ((d[0]<<8)|d[1]) / 8
    // Byte 2-3: Speed = ((d[2]<<8)|d[3]) / 100
    if (len < 4) return;

    uint16_t rawRpm   = ((uint16_t)d[0] << 8) | d[1];
    uint16_t rawSpeed = ((uint16_t)d[2] << 8) | d[3];

    _data.rpm   = rawRpm / 8;
    _data.speed = rawSpeed / 100.0f;
    _data.engineValid = true;
}

void Peugeot307Can::_addAlert(const char* msg) {
    if (_data.alertCount >= VehicleData::MAX_ALERTS) return;
    strncpy(_data.alerts[_data.alertCount], msg, 23);
    _data.alerts[_data.alertCount][23] = '\0';
    _data.alertCount++;
}
