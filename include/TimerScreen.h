#ifndef TimerScreen_H
#define TimerScreen_H

#include <U8g2lib.h>
#include "Icons.h"

// Full screen view of a running timer: title, animation, remaining time and progress bar
class TimerScreen {
    public:
        static void draw(U8G2 *display, const char *title, Icon icon, int remaining, int total, unsigned int frame) {
            float progress = constrain(1.0f - (float) remaining / total, 0.0f, 1.0f);

            display->clearBuffer();

            display->setFont(u8g2_font_6x10_mf);
            drawCentered(display, 64, 9, title);

            if (icon == Icon::Toothbrush)
                Icons::drawToothbrush(display, 0, 0, progress, frame);
            else
                Icons::drawHourglass(display, 31, 32, progress, frame);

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
};

#endif
