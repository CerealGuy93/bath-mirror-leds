#ifndef OtaUpdate_H
#define OtaUpdate_H

#include <ArduinoOTA.h>
#include <esp_ota_ops.h>
#include <atomic>
#include "Actions.h"
#include "config.h"

// Firmware updates over WiFi. Everything here runs in the network task.
//
// A new firmware has to prove itself: only when it gets into the WiFi, and could therefore be
// updated again, it is kept. Otherwise the ESP32 returns to the previous version.
class OtaUpdate {
    public:
        OtaUpdate(ActionQueue &actions) : actions(actions) { }

        void loop(bool wifiConnected) {
            if (wifiConnected) {
                if (!started)
                    start();

                ArduinoOTA.handle(); // blocks during an update and restarts afterwards
            } else if (!confirmed && millis() > CONFIRM_TIMEOUT_MS) {
                confirmed = true;

                if (isUnconfirmed())
                    esp_ota_mark_app_invalid_rollback_and_reboot();
            }
        }

        // 0-100, can be called from any task
        int getProgress() const {
            return progress;
        }

    private:
        static const unsigned long CONFIRM_TIMEOUT_MS = 5 * 60 * 1000UL;

        ActionQueue &actions;
        std::atomic<int> progress{0};
        bool started = false;
        bool confirmed = false;

        void start() {
            started = true;

            ArduinoOTA.setHostname("badspiegel");
            ArduinoOTA.setPassword(OTA_PASSWORD);
            ArduinoOTA.onStart([this]() {
                progress = 0;
                actions.push(ActionType::UpdateStarted);
            });
            ArduinoOTA.onProgress([this](unsigned int done, unsigned int total) {
                progress = total > 0 ? (uint64_t) done * 100 / total : 0;
            });
            ArduinoOTA.onError([this](ota_error_t error) {
                actions.push(ActionType::UpdateFailed);
            });
            ArduinoOTA.begin();

            if (!confirmed && isUnconfirmed())
                esp_ota_mark_app_valid_cancel_rollback();
            confirmed = true;
        }

        static bool isUnconfirmed() {
            esp_ota_img_states_t state;
            return esp_ota_get_state_partition(esp_ota_get_running_partition(), &state) == ESP_OK
                && state == ESP_OTA_IMG_PENDING_VERIFY;
        }
};

// Overrides the Arduino core, which would otherwise confirm each firmware right at boot
extern "C" bool verifyRollbackLater() {
    return true;
}

#endif
