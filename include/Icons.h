#ifndef Icons_H
#define Icons_H

#include <U8g2lib.h>

enum class Icon {
    Light,
    Toothbrush,
    Sunglasses,
    Hourglass
};

// Animated pictures, so the modes can be recognized without reading
class Icons {
    public:
        // Five teeth that get clean (filled) one after another, below a moving brush
        static void drawToothbrush(U8G2 *display, int left, int top, float progress, unsigned int frame) {
            const int teeth = 5;
            int clean = progress * teeth;

            for (int i = 0; i < teeth; i++) {
                if (i < clean)
                    display->drawRBox(left + 3 + i * 11, top + 37, 10, 13, 3);
                else
                    display->drawRFrame(left + 3 + i * 11, top + 37, 10, 13, 3);
            }

            if (progress >= 1)
                return;

            const int travel = 10;
            int step = frame % (2 * travel);
            int x = left + 2 * (step < travel ? step : 2 * travel - step);

            display->drawRBox(x + 2, top + 26, 18, 4, 1); // head
            display->drawBox(x + 20, top + 27, 20, 2);    // handle
            for (int i = 0; i < 8; i++)
                display->drawVLine(x + 4 + i * 2, top + 30, 5);

            // rising foam bubbles
            for (int i = 0; i < 3; i++) {
                int age = (frame + i * 4) % 12;
                display->drawCircle(x + 5 + i * 6, top + 23 - age * 2 / 3, i == 1 ? 2 : 1);
            }
        }

        // The sand level follows the progress, the grains keep falling
        static void drawHourglass(U8G2 *display, int cx, int cy, float progress, unsigned int frame) {
            const int height = 15;

            display->drawBox(cx - 13, cy - height - 3, 27, 2);
            display->drawBox(cx - 13, cy + height + 2, 27, 2);

            int sandTop = (1 - progress) * (height - 2) + 0.5f;
            int sandBottom = progress * (height - 2) + 0.5f;

            for (int d = 0; d <= height; d++) {
                int half = 1 + d * 10 / height;
                display->drawPixel(cx - half, cy - d);
                display->drawPixel(cx + half, cy - d);
                display->drawPixel(cx - half, cy + d);
                display->drawPixel(cx + half, cy + d);

                if (d > 0 && d <= sandTop)
                    display->drawHLine(cx - half + 1, cy - d, 2 * half - 1);
                if (d > height - sandBottom)
                    display->drawHLine(cx - half + 1, cy + d, 2 * half - 1);
            }

            if (progress >= 1)
                return;

            for (int d = 0; d <= height - sandBottom; d++) {
                if ((d + 4 - frame % 4) % 4 < 2)
                    display->drawPixel(cx, cy + d);
            }
        }

        // Light bulb with pulsing rays
        static void drawLight(U8G2 *display, int cx, int cy, unsigned int frame) {
            display->drawDisc(cx, cy, 9);
            display->drawBox(cx - 4, cy + 8, 9, 4);
            display->drawHLine(cx - 4, cy + 13, 9);
            display->drawHLine(cx - 4, cy + 15, 9);
            display->drawHLine(cx - 2, cy + 17, 5);

            // directions in 1/16, from the lower left over the top to the lower right
            static const int8_t rays[][2] = { {-15, 6}, {-15, -6}, {-9, -13}, {0, -16}, {9, -13}, {15, -6}, {15, 6} };
            int step = frame % 8;
            int length = 2 + (step < 4 ? step : 8 - step);

            for (auto &ray : rays) {
                int x1 = cx + ray[0] * 12 / 16, y1 = cy + ray[1] * 12 / 16;
                int x2 = cx + ray[0] * (12 + length) / 16, y2 = cy + ray[1] * (12 + length) / 16;
                display->drawLine(x1, y1, x2, y2);
                display->drawLine(x1 + 1, y1, x2 + 1, y2);
            }
        }

        // Nodding smiley with sunglasses and music notes
        static void drawSunglasses(U8G2 *display, int cx, int cy, unsigned int frame) {
            int y = cy + (frame % 8 < 4 ? 0 : 1);

            display->drawCircle(cx, y, 17);
            display->drawCircle(cx, y, 16);
            display->drawHLine(cx - 15, y - 7, 31);
            display->drawRBox(cx - 13, y - 7, 12, 9, 3);
            display->drawRBox(cx + 2, y - 7, 12, 9, 3);

            for (int i = 0; i < 2; i++)
                display->drawCircle(cx, y + 3, 8 - i, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);

            drawNote(display, cx - 30, cy + 10 - frame % 16);
            drawNote(display, cx + 26, cy + 10 - (frame + 8) % 16);
        }

        static void drawCheckMark(U8G2 *display, int x, int y) {
            for (int i = 0; i < 3; i++) {
                display->drawLine(x, y + i, x + 4, y + 4 + i);
                display->drawLine(x + 4, y + 4 + i, x + 12, y - 4 + i);
            }
        }

    private:
        static void drawNote(U8G2 *display, int x, int y) {
            display->drawDisc(x, y, 2);
            display->drawVLine(x + 2, y - 9, 9);
            display->drawLine(x + 2, y - 9, x + 5, y - 6);
            display->drawLine(x + 2, y - 8, x + 5, y - 5);
        }
};

#endif
