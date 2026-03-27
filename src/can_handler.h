#pragma once

#include <Arduino.h>
#include "driver/twai.h"
#include "config.h"

// Callback type: called when a known CAN frame is received
typedef void (*CanFrameCallback)(uint32_t id, const uint8_t* data, uint8_t len);

class CanHandler {
public:
    CanHandler();

    // Initialize TWAI peripheral. Returns true on success.
    bool begin();

    // Register a callback for incoming frames
    void onFrame(CanFrameCallback cb);

    // Call in main loop — reads pending frames and dispatches them
    void update();

    // True if bus is running
    bool isRunning() const { return _running; }

private:
    bool _running;
    CanFrameCallback _callback;

    // Attempt recovery if bus-off state detected
    void _recoverIfNeeded();
};
