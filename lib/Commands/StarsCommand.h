#ifndef StarsCommand_H
#define StarsCommand_H

#include "Command.h"

// Dark blue night sky with twinkling stars and a shooting star now and then
class StarsCommand : public Command {
    public:
        StarsCommand() : Command(NULL, true, 40) {
            for (auto &star : stars) {
                relocate(star);
                star.phase = random8(255);
            }
        }

    protected:
        void Update(int percent) override {
            fill_solid(leds, NUM_LEDS, CRGB(0, 0, 24));

            for (auto &star : stars) {
                if (star.phase + star.speed > 255)
                    relocate(star);
                else
                    star.phase += star.speed;

                uint8_t level = star.phase < 128 ? star.phase * 2 : (255 - star.phase) * 2;
                leds[star.led] += CRGB(level, level, level);
            }

            drawShootingStar();
            FastLED.show();
        }

    private:
        static const int STARS = 20;
        static const int TAIL = 8;
        static const int FLIGHT = 50; // LEDs

        struct Star {
            uint8_t led;
            uint8_t phase; // 0 dark, 128 brightest, 255 dark again
            uint8_t speed;
        };

        Star stars[STARS];
        int waitTicks = 150;
        int flightStart = 0;
        int flightPosition = 0;

        void relocate(Star &star) {
            star.led = random8(NUM_LEDS);
            star.phase = 0;
            star.speed = 2 + random8(4);
        }

        void drawShootingStar() {
            if (waitTicks > 0) {
                waitTicks--;
                return;
            }

            for (int i = 0; i < TAIL; i++) {
                uint8_t level = 255 >> i;
                if (flightPosition - i >= 0)
                    leds[(flightStart + flightPosition - i) % NUM_LEDS] += CRGB(level, level, level);
            }

            flightPosition += 2;
            if (flightPosition >= FLIGHT) {
                flightPosition = 0;
                flightStart = random8(NUM_LEDS);
                waitTicks = 250 + random8(250); // 10 to 20s
            }
        }
};

#endif
