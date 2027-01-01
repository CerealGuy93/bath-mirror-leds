#ifndef BrushScreen_H
#define BrushScreen_H

#include <U8g2lib.h>
#include <BrushCommand.h>
#include "Icons.h"

// Full screen view while brushing: shows which teeth are next, the remaining time and the progress.
// Order and movements follow the KAI method that children learn in Germany, see
// https://www.kindergesundheit-info.de (Zähneputzen mit KAI).
class BrushScreen {
    public:
        static void draw(U8G2 *display, int remaining, int total, unsigned int frame) {
            display->clearBuffer();

            if (remaining > 0)
                drawGuide(display, remaining, total, frame);
            else
                drawCelebration(display, frame);

            display->sendBuffer();
        }

    private:
        // Left and right as in a mirror
        enum Section { ChewingLower, ChewingUpper, OuterLeft, OuterRight, InnerLower, InnerUpper };

        static void drawGuide(U8G2 *display, int remaining, int total, unsigned int frame) {
            static const char *const titles[BRUSH_SECTIONS] = {
                "Kauflächen unten", "Kauflächen oben", "Außen links", "Außen rechts", "Innen unten", "Innen oben"
            };
            int elapsed = constrain(total - remaining, 0, total - 1);
            int section = elapsed * BRUSH_SECTIONS / total;
            float progress = (float) elapsed * BRUSH_SECTIONS / total - section; // within the section

            display->setFont(u8g2_font_6x10_mf);
            drawCentered(display, 64, 9, titles[section]);

            if (section <= ChewingUpper)
                drawChewing(display, section == ChewingUpper, frame);
            else if (section <= OuterRight)
                drawOuter(display, section == OuterRight, progress, frame);
            else
                drawInner(display, section == InnerUpper, progress, frame);

            char text[8];
            snprintf(text, sizeof(text), "%d:%02d", remaining / 60, remaining % 60);
            display->setFont(u8g2_font_logisoso18_tn);
            drawCentered(display, 97, 41, text);

            // one box per section
            for (int i = 0; i < BRUSH_SECTIONS; i++) {
                int x = i * 22;
                display->drawFrame(x, 55, 18, 9);
                int width = i < section ? 14 : i == section ? (int) (progress * 14) : 0;
                if (width > 0)
                    display->drawBox(x + 2, 57, width, 5);
            }
        }

        static void drawTooth(U8G2 *display, int x, int y, int height, bool filled) {
            if (filled)
                display->drawRBox(x, y, 9, height, 2);
            else
                display->drawRFrame(x, y, 9, height, 2);
        }

        // Open mouth, the brush scrubs back and forth on the blinking row
        static void drawChewing(U8G2 *display, bool upper, unsigned int frame) {
            bool blink = frame % 8 < 4;

            for (int i = 0; i < 6; i++) {
                drawTooth(display, 1 + i * 10, 13, 12, upper && blink);
                drawTooth(display, 1 + i * 10, 40, 12, upper || blink);
            }

            // short strokes, while slowly moving along the row
            int step = frame / 2 % 38;
            int x = 4 + (step < 19 ? step : 38 - step) + (frame % 4 < 2 ? 0 : 5);
            int y = upper ? 30 : 32;

            display->drawBox(x, y, 15, 3);
            display->drawHLine(x + 15, y + 1, 18);
            for (int i = 0; i < 8; i++)
                display->drawVLine(x + i * 2, upper ? y - 4 : y + 3, 4);
        }

        // Closed teeth, the brush circles from the middle to one side
        static void drawOuter(U8G2 *display, bool right, float progress, unsigned int frame) {
            int current = constrain((int) (progress * 3), 0, 2);

            for (int i = 0; i < 6; i++) {
                bool isRight = i >= 3;
                int fromMiddle = isRight ? i - 3 : 2 - i;
                bool filled = isRight == right
                    ? fromMiddle < current || (fromMiddle == current && frame % 8 < 4)
                    : right; // the left side is done first

                drawTooth(display, 1 + i * 10, 17, 15, filled);
                drawTooth(display, 1 + i * 10, 33, 15, filled);
            }

            static const int8_t circle[][2] = { {0, -7}, {4, -5}, {6, 0}, {4, 5}, {0, 7}, {-4, 5}, {-6, 0}, {-4, -5} };
            auto &offset = circle[frame % 8];
            int x = constrain((right ? 35 + current * 10 : 25 - current * 10) + offset[0], 10, 51); // stays visible
            int y = 32 + offset[1];

            // dark edge, so the brush is visible in front of the teeth
            int handleStart = right ? x : 0, handleLength = right ? 62 - x : x;
            display->setDrawColor(0);
            display->drawBox(x - 8, y - 5, 17, 11);
            if (handleLength > 0)
                display->drawBox(handleStart, y - 2, handleLength, 5);
            display->setDrawColor(1);
            display->drawRBox(x - 6, y - 3, 13, 7, 2);
            if (handleLength > 0)
                display->drawBox(handleStart, y - 1, handleLength, 3);
        }

        // View into the jaw, the brush wipes from the gums to the teeth, one tooth after another
        static void drawInner(U8G2 *display, bool upper, float progress, unsigned int frame) {
            const int teeth = 9;
            int current = constrain((int) (progress * teeth), 0, teeth - 1);
            // the front teeth are at the bottom for the lower jaw, at the top for the upper jaw
            int centerY = upper ? 46 : 19;
            int direction = upper ? -1 : 1;

            for (int i = 0; i < teeth; i++) {
                int x = 30 - 25 * cosf(i * PI / (teeth - 1));
                int y = centerY + direction * 27 * sinf(i * PI / (teeth - 1));

                if (i < current || (i == current && frame % 8 < 4))
                    display->drawDisc(x, y, 4);
                else
                    display->drawCircle(x, y, 4);
            }

            float reach = 0.35f + frame % 4 * 0.1f;
            float angle = current * PI / (teeth - 1);
            int x = 30 - 25 * reach * cosf(angle);
            int y = centerY + direction * 27 * reach * sinf(angle);

            display->drawRBox(x - 4, y - 3, 9, 7, 2);
            for (int i = -1; i <= 1; i++) // handle
                display->drawLine(x + i, y, 30 + i, upper ? 51 : 14);
        }

        // Dancing, laughing tooth and twinkling stars
        static void drawCelebration(U8G2 *display, unsigned int frame) {
            int x = 34 + (frame % 8 < 4 ? -2 : 2);
            int y = frame % 4 < 2 ? 10 : 7;

            display->drawRBox(x - 17, y, 34, 30, 9);
            display->drawRBox(x - 15, y + 20, 12, 25, 5);
            display->drawRBox(x + 3, y + 20, 12, 25, 5);

            display->setDrawColor(0);
            display->drawDisc(x - 7, y + 10, 2);
            display->drawDisc(x + 6, y + 10, 2);
            display->drawDisc(x, y + 17, 7, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
            display->setDrawColor(1);

            display->setFont(u8g2_font_helvB14_tf);
            drawCentered(display, 94, 39, "Super!");

            static const uint8_t stars[][2] = { {72, 11}, {94, 15}, {117, 9}, {71, 54}, {95, 53}, {118, 55}, {6, 8}, {6, 50} };
            int i = 0;
            for (auto &star : stars)
                Icons::drawStar(display, star[0], star[1], frame + 3 * i++);
        }

        static void drawCentered(U8G2 *display, int center, int y, const char *text) {
            display->drawUTF8(center - display->getUTF8Width(text) / 2, y, text);
        }
};

#endif
