#ifndef MenuScreen_H
#define MenuScreen_H

#include <U8g2lib.h>
#include "Icons.h"

// Full screen page of one menu entry: title, animated icon and a dot per entry
class MenuScreen {
    public:
        // minutes is only used by the hourglass, isActive marks the mode that is running
        static void draw(U8G2 *display, const char *title, Icon icon, int minutes, bool isActive, int index, int count, unsigned int frame) {
            display->clearBuffer();

            display->setFont(u8g2_font_helvB12_tf);
            display->drawUTF8(64 - display->getUTF8Width(title) / 2, 13, title);

            switch (icon) {
                case Icon::Light:
                    Icons::drawLight(display, 64, 35, frame);
                    break;
                case Icon::Toothbrush:
                    Icons::drawToothbrush(display, 34, 4, (frame / 8 % 5) / 5.0f + 0.01f, frame);
                    break;
                case Icon::Sunglasses:
                    Icons::drawSunglasses(display, 64, 35, frame);
                    break;
                case Icon::Hourglass:
                    drawTimer(display, minutes, frame);
                    break;
            }

            if (isActive)
                Icons::drawCheckMark(display, 110, 35);

            for (int i = 0; i < count; i++) {
                int x = 64 - (count - 1) * 5 + i * 10;
                if (i == index)
                    display->drawDisc(x, 60, 3);
                else
                    display->drawCircle(x, 60, 1);
            }

            display->sendBuffer();
        }

    private:
        // Longer timers have more sand, 15 minutes fill the hourglass
        static void drawTimer(U8G2 *display, int minutes, unsigned int frame) {
            Icons::drawHourglass(display, 42, 36, 1 - constrain(minutes / 15.0f, 0.0f, 1.0f), frame);

            char text[8];
            snprintf(text, sizeof(text), "%d", minutes);
            display->setFont(u8g2_font_logisoso24_tn);
            display->drawUTF8(80 - display->getUTF8Width(text) / 2, 48, text);
        }
};

#endif
