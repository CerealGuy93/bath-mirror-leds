#ifndef IdleCommand_H
#define IdleCommand_H

#include "Command.h"
#include <StaticStuff.h>

class IdleCommand : public Command {
    public:
        IdleCommand(CRGB color) : Command(NULL, true) {
            this->color = color;
        }

    protected:
        void OnInit() override {
            for(int led = 0; led < NUM_LEDS; led++) { 
                leds[led] = this->color; 
            }

            FastLED.show();
        }

    private:
        CRGB color;
};

#endif