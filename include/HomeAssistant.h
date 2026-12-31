#ifndef HomeAssistant_H
#define HomeAssistant_H

#include <WiFi.h>
#include <ArduinoHA.h>
#include <esp_mac.h>
#include <atomic>
#include <vector>
#include "Actions.h"
#include "Renderer.h"
#include "config.h"

// Exposes every menu entry as a button entity and the mirror itself as a dimmable
// light in Home Assistant (MQTT discovery).
// Runs in its own task, because connecting to WiFi/MQTT blocks and must not
// interfere with the hardware buttons or a running timer.
class HomeAssistant {
    public:
        HomeAssistant(ActionQueue &actions, const std::vector<MenuEntry> &entries)
            : mqtt(client, device, entries.size() + 1), light("licht", HALight::BrightnessFeature), actions(actions), entries(entries) {
            instance = this;
        }

        void setup() {
            uint8_t mac[6];
            esp_read_mac(mac, ESP_MAC_WIFI_STA);

            device.setUniqueId(mac, sizeof(mac));
            device.enableExtendedUniqueIds();
            device.setName("Badspiegel");
            device.enableSharedAvailability();
            device.enableLastWill();

            for (auto &entry : entries) {
                auto button = new HAButton(entry.id);
                button->setName(entry.text);
                button->onCommand(onButtonCommand);
                buttons.push_back(button);
            }

            light.setName("Licht");
            light.setIcon("mdi:mirror-rectangle");
            light.onStateCommand(onStateCommand);
            light.onBrightnessCommand(onBrightnessCommand);

            xTaskCreatePinnedToCore(runTask, "homeassistant", 8192, this, 1, NULL, 0);
        }

        // Can be called from any task, the network task publishes the values.
        void reportPower(bool on) {
            currentPower = on;
        }

        void reportBrightness(uint8_t value) {
            currentBrightness = value;
        }

    private:
        static const unsigned long WIFI_RETRY_MS = 30000;
        static HomeAssistant *instance;

        WiFiClient client;
        HADevice device;
        HAMqtt mqtt;
        HALight light; // must be declared after mqtt
        std::atomic<bool> currentPower{false};
        std::atomic<uint8_t> currentBrightness{255};
        ActionQueue &actions;
        const std::vector<MenuEntry> &entries;
        std::vector<HAButton*> buttons;

        static void onButtonCommand(HAButton *sender) {
            for (size_t i = 0; i < instance->buttons.size(); i++) {
                if (instance->buttons[i] == sender) {
                    instance->actions.push(ActionType::RunEntry, i);
                    return;
                }
            }
        }

        static void onStateCommand(bool state, HALight *sender) {
            instance->actions.push(state ? ActionType::TurnOn : ActionType::TurnOff);
        }

        static void onBrightnessCommand(uint8_t brightness, HALight *sender) {
            instance->actions.push(ActionType::SetBrightness, max<uint8_t>(brightness, 1));
        }

        void syncState() {
            bool power = currentPower;
            uint8_t brightness = currentBrightness;

            if (mqtt.isConnected()) {
                // only publishes changes
                light.setState(power);
                light.setBrightness(brightness);
            } else {
                // published on connect
                light.setCurrentState(power);
                light.setCurrentBrightness(brightness);
            }
        }

        static void runTask(void *self) {
            static_cast<HomeAssistant*>(self)->run();
        }

        void run() {
            WiFi.mode(WIFI_STA);
            WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
            mqtt.begin(MQTT_HOST, MQTT_PORT, MQTT_USER, MQTT_PASSWORD);

            auto lastWifiAttempt = millis();

            for (;;) {
                if (WiFi.status() == WL_CONNECTED) {
                    lastWifiAttempt = millis();
                } else if (millis() - lastWifiAttempt > WIFI_RETRY_MS) {
                    // e.g. the router boots slower than the mirror after a power outage
                    lastWifiAttempt = millis();
                    WiFi.disconnect();
                    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
                }

                syncState();

                if (WiFi.status() == WL_CONNECTED)
                    mqtt.loop();

                vTaskDelay(pdMS_TO_TICKS(10));
            }
        }
};

HomeAssistant *HomeAssistant::instance = NULL;

#endif
