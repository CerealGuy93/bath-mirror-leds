#ifndef ChilModeCommand_H
#define ChilModeCommand_H

#include "Command.h"

// Green/orange gradient that slowly travels around the mirror (one round in ~30s)
class ChilModeCommand : public Command {
    public:
        ChilModeCommand() : Command(NULL, true, 40) { }

    protected:
        void Update(int percent) override {
            phase += 65536 / (30000 / 40);

            for (int i = 0; i < NUM_LEDS; i++) {
                uint16_t angle = phase + i * 65536L / NUM_LEDS;
                uint8_t amount = (sin16(angle) + 32768L) >> 8;
                leds[i] = blend(CRGB(CRGB::Green), CRGB(CRGB::Orange), amount);
            }

            FastLED.show();
        }

    private:
        uint16_t phase = 0;
};

#endif
