#ifndef TimerScreen_H
#define TimerScreen_H

#include <U8g2lib.h>

enum class TimerAnimation {
    Hourglass,
    Toothbrush
};

// Full screen view of a running timer: title, animation, remaining time and progress bar
class TimerScreen {
    public:
        static void draw(U8G2 *display, const char *title, TimerAnimation animation, int remaining, int total, unsigned int frame) {
            float progress = constrain(1.0f - (float) remaining / total, 0.0f, 1.0f);

            display->clearBuffer();

            display->setFont(u8g2_font_6x10_mf);
            drawCentered(display, 64, 9, title);

            if (animation == TimerAnimation::Toothbrush)
                drawToothbrush(display, progress, frame);
            else
                drawHourglass(display, progress, frame);

            if (remaining > 0) {
                char text[8];
                snprintf(text, sizeof(text), "%d:%02d", remaining / 60, remaining % 60);
                display->setFont(u8g2_font_logisoso18_tn);
                drawCentered(display, 96, 41, text);
            } else {
                display->setFont(u8g2_font_helvB12_tf);
                drawCentered(display, 96, 38, "Fertig!");
            }

            drawProgressBar(display, progress);
            display->sendBuffer();
        }

        // percent -1 means that the update failed
        static void drawUpdate(U8G2 *display, int percent) {
            display->clearBuffer();

            display->setFont(u8g2_font_helvB12_tf);
            drawCentered(display, 64, 18, "Update");

            display->setFont(u8g2_font_6x10_mf);
            if (percent < 0) {
                drawCentered(display, 64, 38, "Fehlgeschlagen");
            } else {
                drawCentered(display, 64, 38, "Nicht ausstecken");
                drawProgressBar(display, percent / 100.0f);
            }

            display->sendBuffer();
        }

    private:
        static void drawProgressBar(U8G2 *display, float progress) {
            display->drawRFrame(0, 53, 128, 11, 3);
            int width = 124 * progress;
            if (width > 0)
                display->drawBox(2, 55, width, 7);
        }

        static void drawCentered(U8G2 *display, int center, int y, const char *text) {
            display->drawUTF8(center - display->getUTF8Width(text) / 2, y, text);
        }

        // Five teeth that get clean (filled) one after another, below a moving brush
        static void drawToothbrush(U8G2 *display, float progress, unsigned int frame) {
            const int teeth = 5;
            int clean = progress * teeth;

            for (int i = 0; i < teeth; i++) {
                if (i < clean)
                    display->drawRBox(3 + i * 11, 37, 10, 13, 3);
                else
                    display->drawRFrame(3 + i * 11, 37, 10, 13, 3);
            }

            if (progress >= 1)
                return;

            const int travel = 10;
            int step = frame % (2 * travel);
            int x = 2 * (step < travel ? step : 2 * travel - step);

            display->drawRBox(x + 2, 26, 18, 4, 1); // head
            display->drawBox(x + 20, 27, 20, 2);    // handle
            for (int i = 0; i < 8; i++)
                display->drawVLine(x + 4 + i * 2, 30, 5);

            // rising foam bubbles
            for (int i = 0; i < 3; i++) {
                int age = (frame + i * 4) % 12;
                display->drawCircle(x + 5 + i * 6, 23 - age * 2 / 3, i == 1 ? 2 : 1);
            }
        }

        // The sand level follows the progress, the grains keep falling
        static void drawHourglass(U8G2 *display, float progress, unsigned int frame) {
            const int cx = 31, cy = 32, height = 15;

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
};

#endif
