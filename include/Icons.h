#ifndef Icons_H
#define Icons_H

#include <U8g2lib.h>

enum class Icon {
    Light,
    Toothbrush,
    Sunglasses,
    Rainbow,
    Fish,
    Night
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

        // The bands light up one after another
        static void drawRainbow(U8G2 *display, int cx, int cy, unsigned int frame) {
            for (int band = 0; band < 4; band++) {
                int radius = 14 + band * 5;
                int width = (int) (frame / 2 % 4) == band ? 4 : 2;
                for (int i = 0; i < width; i++) {
                    display->drawCircle(cx, cy, radius + i, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
                }
            }

            for (int side = -1; side <= 1; side += 2) {
                display->drawDisc(cx + side * 22 - 7, cy, 4);
                display->drawDisc(cx + side * 22, cy - 2, 6);
                display->drawDisc(cx + side * 22 + 7, cy, 4);
            }
        }

        // Swimming fish with rising air bubbles
        static void drawFish(U8G2 *display, int cx, int cy, unsigned int frame) {
            static const int8_t sway[] = { 0, 1, 2, 3, 3, 2, 1, 0, -1, -2, -3, -3, -2, -1 };
            int x = cx + sway[frame / 2 % sizeof(sway)];
            int tail = frame % 4 < 2 ? 2 : -2;

            display->drawFilledEllipse(x, cy, 16, 10);
            display->drawTriangle(x - 12, cy, x - 26, cy - 9 + tail, x - 26, cy + 9 + tail);
            display->drawTriangle(x - 6, cy - 8, x + 5, cy - 9, x - 7, cy - 15);

            display->setDrawColor(0);
            display->drawDisc(x + 8, cy - 3, 2);
            display->drawLine(x + 10, cy + 4, x + 15, cy + 3);
            display->drawCircle(x, cy, 5, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_UPPER_LEFT);
            display->setDrawColor(1);

            for (int i = 0; i < 3; i++) {
                int age = (frame + i * 8) % 24;
                display->drawCircle(cx + 27 + i * 4 % 7, cy + 11 - age, 1 + age / 10);
            }
        }

        // Crescent moon and twinkling stars
        static void drawNight(U8G2 *display, int cx, int cy, unsigned int frame) {
            display->drawDisc(cx, cy, 15);
            display->setDrawColor(0);
            display->drawDisc(cx + 8, cy - 4, 13);
            display->setDrawColor(1);

            static const int8_t stars[][2] = { {-34, -10}, {-27, 10}, {9, -5}, {27, -12}, {33, 9}, {-42, 4} };
            int i = 0;
            for (auto &star : stars)
                drawStar(display, cx + star[0], cy + star[1], frame + 3 * i++);
        }

        // Grows and shrinks with the frames
        static void drawStar(U8G2 *display, int x, int y, unsigned int frame) {
            int step = frame % 16 / 2;
            int size = step < 4 ? 1 + step : 8 - step;

            display->drawHLine(x - size, y, 2 * size + 1);
            display->drawVLine(x, y - size, 2 * size + 1);
            if (size > 2)
                display->drawBox(x - 1, y - 1, 3, 3);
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
