#ifndef BrushCommand_H
#define BrushCommand_H

#include "Command.h"

const int BRUSH_SECTIONS = 6; // areas of the teeth, each gets the same time

// Toothbrushing timer: the strip fills from red to green, flashes when it is time
// for the next area and celebrates with a rainbow at the end.
class BrushCommand : public Command {
    public:
        BrushCommand(void(*onFinish)()) : Command(onFinish, false, 50), startedAt(millis()) { }

        void OnInit() override { startedAt = millis(); }

        bool KeepsAwake() override { return true; }

        int RemainingSeconds() override {
            auto elapsed = millis() - startedAt;
            return elapsed < BRUSH_MS ? (BRUSH_MS - elapsed + 999) / 1000 : 0;
        }

        int TotalSeconds() override { return BRUSH_MS / 1000; }

    protected:
        void Update(int percent) override {
            auto elapsed = millis() - startedAt;

            if (elapsed >= BRUSH_MS + CELEBRATION_MS)
                this->Finish();
            else if (elapsed >= BRUSH_MS)
                celebrate();
            else
                showProgress(elapsed);
        }

    private:
        static const unsigned long BRUSH_MS = 3 * 60 * 1000UL;
        static const unsigned long CELEBRATION_MS = 8000;
        static const unsigned long SECTION_MS = BRUSH_MS / BRUSH_SECTIONS;
        static const int FLASH = -1;

        unsigned long startedAt;
        int shown = -2;
        uint8_t hue = 0;

        void showProgress(unsigned long elapsed) {
            auto sinceChange = elapsed % SECTION_MS;
            bool flash = elapsed >= SECTION_MS && sinceChange < 1000 && sinceChange / 250 % 2 == 0;

            int state = flash ? FLASH : elapsed * NUM_LEDS / BRUSH_MS;
            if (state == shown)
                return;
            shown = state;

            for (int i = 0; i < NUM_LEDS; i++)
                leds[i] = flash ? CRGB::Blue : i < state ? CRGB::Green : CRGB::Red;

            FastLED.show();
        }

        void celebrate() {
            hue += 6;

            for (int i = 0; i < NUM_LEDS; i++)
                leds[i] = CHSV(hue + i * 256 / NUM_LEDS, 255, 255);
            for (int i = 0; i < 4; i++)
                leds[random8(NUM_LEDS)] = CRGB::White;

            FastLED.show();
        }
};

#endif
