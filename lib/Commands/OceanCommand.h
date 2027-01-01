#ifndef OceanCommand_H
#define OceanCommand_H

#include "Command.h"

// Blue and turquoise waves that move against each other, with glints of light where they meet
class OceanCommand : public Command {
    public:
        OceanCommand() : Command(NULL, true, 40) { }

    protected:
        void Update(int percent) override {
            phaseA += 220;
            phaseB += 150;

            for (int i = 0; i < NUM_LEDS; i++) {
                // whole number of waves, so there is no seam where the strip ends
                uint16_t angleA = i * 65536L * 3 / NUM_LEDS + phaseA;
                uint16_t angleB = i * 65536L * 5 / NUM_LEDS - phaseB;
                int height = (sin16(angleA) + sin16(angleB) + 65536L) >> 9; // 0-255

                leds[i] = blend(CRGB(0, 10, 110), CRGB(0, 190, 150), height);
                if (height > 220)
                    leds[i] = blend(leds[i], CRGB(160, 255, 255), (height - 220) * 5);
            }

            FastLED.show();
        }

    private:
        uint16_t phaseA = 0;
        uint16_t phaseB = 0;
};

#endif
