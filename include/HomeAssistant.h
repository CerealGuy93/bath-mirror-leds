#ifndef HomeAssistant_H
#define HomeAssistant_H

#include <WiFi.h>
#include <ArduinoHA.h>
#include <esp_mac.h>
#include <atomic>
#include <vector>
#include "Actions.h"
#include "Renderer.h"
#include "OtaUpdate.h"
#include "config.h"

#ifndef TIMEZONE // can be changed in config.h
#define TIMEZONE "CET-1CEST,M3.5.0,M10.5.0/3"
#endif

// Exposes every menu entry as a button entity and the mirror itself as a dimmable
// light in Home Assistant (MQTT discovery), plus sensors for mode and remaining time.
// Runs in its own task, because connecting to WiFi/MQTT blocks and must not
// interfere with the hardware buttons or a running mode.
class HomeAssistant {
    public:
        HomeAssistant(ActionQueue &actions, const std::vector<MenuEntry> &entries, OtaUpdate &ota)
            : mqtt(client, device, entries.size() + 4), light("licht", HALight::BrightnessFeature | HALight::RGBFeature),
              mode("modus"), remaining("restzeit"), autoOff("auto_aus"), actions(actions), entries(entries), ota(ota) {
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
            light.onRGBColorCommand(onColorCommand);

            mode.setName("Modus");
            mode.setIcon("mdi:format-list-bulleted");

            remaining.setName("Restzeit");
            remaining.setDeviceClass("duration");
            remaining.setUnitOfMeasurement("s");

            autoOff.setName("Automatisch aus nach");
            autoOff.setIcon("mdi:timer-off-outline");
            autoOff.setUnitOfMeasurement("min");
            autoOff.setMin(1);
            autoOff.setMax(120);
            autoOff.setMode(HANumber::ModeBox);
            autoOff.onCommand(onAutoOffCommand);

            mqtt.onConnected(removeOldEntities);

            xTaskCreatePinnedToCore(runTask, "homeassistant", 10240, this, 1, NULL, 0);
        }

        // Can be called from any task, the network task publishes the values.
        void reportPower(bool on) {
            currentPower = on;
        }

        void reportBrightness(uint8_t value) {
            currentBrightness = value;
        }

        void reportColor(uint32_t rgb) {
            currentColor = rgb;
        }

        // entryIndex -1 means off
        void reportMode(int entryIndex) {
            currentMode = entryIndex;
        }

        void reportRemaining(int seconds) {
            // steps of 5s, to not flood the Home Assistant history
            currentRemaining = (seconds + 4) / 5 * 5;
        }

        void reportAutoOff(uint8_t minutes) {
            currentAutoOff = minutes;
        }

    private:
        static const unsigned long WIFI_RETRY_MS = 30000;
        static HomeAssistant *instance;

        WiFiClient client;
        HADevice device;
        HAMqtt mqtt;
        // entities must be declared after mqtt
        HALight light;
        HASensor mode;
        HASensorNumber remaining;
        HANumber autoOff;
        std::atomic<bool> currentPower{false};
        std::atomic<uint8_t> currentBrightness{255};
        std::atomic<uint32_t> currentColor{0};
        std::atomic<int> currentMode{-1};
        std::atomic<uint16_t> currentRemaining{0};
        std::atomic<uint8_t> currentAutoOff{10};
        static const int NOT_PUBLISHED = -2;
        int publishedMode = NOT_PUBLISHED;
        ActionQueue &actions;
        const std::vector<MenuEntry> &entries;
        OtaUpdate &ota;
        std::vector<HAButton*> buttons;

        // Home Assistant remembers entities of earlier versions until an empty config is sent
        static void removeOldEntities() {
            for (auto id : { "timer_5min", "timer_10min", "timer_15min" }) {
                char topic[128];
                snprintf(topic, sizeof(topic), "%s/button/%s/%s/config", instance->mqtt.getDiscoveryPrefix(), instance->device.getUniqueId(), id);
                instance->mqtt.publish(topic, "", true);
            }
        }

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

        static void onColorCommand(HALight::RGBColor color, HALight *sender) {
            uint32_t rgb = (uint32_t)color.red << 16 | (uint32_t)color.green << 8 | color.blue;

            if (rgb != 0) // black would look like a broken light
                instance->actions.push(ActionType::SetColor, rgb);
        }

        static void onAutoOffCommand(HANumeric number, HANumber *sender) {
            if (number.isSet())
                instance->actions.push(ActionType::SetAutoOff, constrain(number.toFloat(), 1, 120));
        }

        void syncState() {
            bool power = currentPower;
            uint8_t brightness = currentBrightness;
            uint32_t rgb = currentColor;
            HALight::RGBColor color(rgb >> 16, rgb >> 8, rgb);
            uint16_t seconds = currentRemaining;
            uint8_t minutes = currentAutoOff;
            int modeIndex = currentMode;

            if (mqtt.isConnected()) {
                // only publishes changes
                light.setState(power);
                light.setBrightness(brightness);
                light.setRGBColor(color);
                remaining.setValue(seconds);
                autoOff.setState(minutes);

                // HASensor does not remember its value, so track it here
                if (modeIndex != publishedMode && mode.setValue(modeIndex < 0 ? "Aus" : entries[modeIndex].text))
                    publishedMode = modeIndex;
            } else {
                // published on connect
                light.setCurrentState(power);
                light.setCurrentBrightness(brightness);
                light.setCurrentRGBColor(color);
                remaining.setCurrentValue(seconds);
                autoOff.setCurrentState(minutes);
                publishedMode = NOT_PUBLISHED;
            }
        }

        static void runTask(void *self) {
            static_cast<HomeAssistant*>(self)->run();
        }

        void run() {
            WiFi.mode(WIFI_STA);
            WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
            configTzTime(TIMEZONE, "pool.ntp.org", "time.nist.gov");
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

                ota.loop(WiFi.status() == WL_CONNECTED);

                vTaskDelay(pdMS_TO_TICKS(10));
            }
        }
};

HomeAssistant *HomeAssistant::instance = NULL;

#endif
