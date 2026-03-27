#include "can_handler.h"

CanHandler::CanHandler() : _running(false), _callback(nullptr) {}

bool CanHandler::begin() {
    // General config: listen-only mode avoids disturbing the bus
    // Set to TWAI_MODE_NORMAL if you ever need to send frames
    twai_general_config_t g_config = TWAI_GENERAL_CONFIG_DEFAULT(
        CAN_TX_PIN, CAN_RX_PIN, TWAI_MODE_LISTEN_ONLY
    );

    twai_timing_config_t t_config = CAN_SPEED;

    // Accept all frames (no hardware filtering)
    twai_filter_config_t f_config = TWAI_FILTER_CONFIG_ACCEPT_ALL();

    if (twai_driver_install(&g_config, &t_config, &f_config) != ESP_OK) {
        Serial.println("[CAN] Driver install failed");
        return false;
    }

    if (twai_start() != ESP_OK) {
        Serial.println("[CAN] Start failed");
        return false;
    }

    _running = true;
    Serial.println("[CAN] Bus started at 125 kbps (listen-only)");
    return true;
}

void CanHandler::onFrame(CanFrameCallback cb) {
    _callback = cb;
}

void CanHandler::update() {
    if (!_running || !_callback) return;

    _recoverIfNeeded();

    twai_message_t msg;
    // Drain up to 10 frames per call to avoid blocking the loop
    for (int i = 0; i < 10; i++) {
        esp_err_t res = twai_receive(&msg, pdMS_TO_TICKS(0));
        if (res != ESP_OK) break;

        if (!msg.rtr) {
            _callback(msg.identifier, msg.data, msg.data_length_code);
        }
    }
}

void CanHandler::_recoverIfNeeded() {
    twai_status_info_t status;
    if (twai_get_status_info(&status) != ESP_OK) return;

    if (status.state == TWAI_STATE_BUS_OFF) {
        Serial.println("[CAN] Bus-off detected, recovering...");
        twai_initiate_recovery();
    } else if (status.state == TWAI_STATE_STOPPED) {
        twai_start();
    }
}
