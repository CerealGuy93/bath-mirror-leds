#ifndef TimerCommand_H
#define TimerCommand_H

#include "Command.h"
#include <ColorSet.h>
#include <StaticStuff.h>

class TimerCommand : public Command {
    public:
        CRGB colorProgress, colorBackground;
        TimerCommand(void(*onFinish)(), int seconds, CRGB colorProgress, CRGB colorBackground) : Command(onFinish, false, 1000, seconds) {
            this->colorProgress = colorProgress;
            this->colorBackground = colorBackground;
        }

        bool KeepsAwake() override { return true; }

        int RemainingSeconds() override {
            return currentTick < ticksTotal ? ticksTotal - currentTick : 0;
        }

        int TotalSeconds() override { return ticksTotal; }

    protected:
        void Update(int percent) override {
            if (blinkStep > 0 || percent > this->ticksTotal) {
                this->blink();
                return;
            }

            auto ledsOn = NUM_LEDS / static_cast<float>(this->ticksTotal) * percent;
            auto ledInt = (int) floor(ledsOn);
            Serial.printf("Turning on %d (%f) LEDS\n", ledInt, ledsOn);

            FastLED.clear();

            for (int i = 0; i < ledInt; i++)
            {
                leds[i] = this->colorProgress;
            }


            for (int i = ledInt; i < NUM_LEDS; i++)
            {
                leds[i] = this->colorBackground;                
            }
            
            FastLED.show();
        }

    private:
        static const int BLINK_STEPS = 6;
        int blinkStep = 0;

        // One step per tick instead of waiting, so the buttons stay responsive
        void blink() {
            if (blinkStep == BLINK_STEPS) {
                this->Finish();
                return;
            }

            this->tickMs = 500;
            fill_solid(leds, NUM_LEDS, blinkStep % 2 == 0 ? CRGB::Green : CRGB::YellowGreen);
            FastLED.show();
            blinkStep++;
        }
};

#endif
