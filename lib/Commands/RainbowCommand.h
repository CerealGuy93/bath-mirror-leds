#ifndef RainbowCommand_H
#define RainbowCommand_H

#include "Command.h"

// Rainbow that travels around the mirror (one round in ~20s)
class RainbowCommand : public Command {
    public:
        RainbowCommand() : Command(NULL, true, 40) { }

    protected:
        void Update(int percent) override {
            phase += 65536 / (20000 / 40);

            for (int i = 0; i < NUM_LEDS; i++)
                leds[i] = CHSV((phase >> 8) + i * 256 / NUM_LEDS, 255, 255);

            FastLED.show();
        }

    private:
        uint16_t phase = 0;
};

#endif
