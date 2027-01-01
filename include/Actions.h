#ifndef Actions_H
#define Actions_H

#include <Arduino.h>

// Buttons (esp_timer task) and Home Assistant (network task) only enqueue actions.
// loop() is the single consumer, so LEDs and display are never touched concurrently.
enum class ActionType : uint8_t {
    // from the hardware buttons
    NextEntry,
    SelectEntry,
    CycleBrightness,
    TogglePower,
    Wake,
    // from Home Assistant
    TurnOn,
    TurnOff,
    SetBrightness,
    SetAutoOff,
    SetColor,
    RunEntry,
    // from the firmware update
    UpdateStarted,
    UpdateFailed
};

struct Action {
    ActionType type;
    uint32_t value; // RunEntry: entry index, SetBrightness: 1-255, SetAutoOff: minutes, SetColor: 0xRRGGBB
};

class ActionQueue {
    public:
        void setup() {
            queue = xQueueCreate(10, sizeof(Action));
        }

        void push(ActionType type, uint32_t value = 0) {
            Action action = { type, value };
            xQueueSend(queue, &action, 0);
        }

        bool pop(Action &action) {
            return xQueueReceive(queue, &action, 0) == pdTRUE;
        }

    private:
        QueueHandle_t queue = NULL;
};

#endif
