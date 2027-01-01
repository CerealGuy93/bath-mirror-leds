#ifndef MenuScreen_H
#define MenuScreen_H

#include <U8g2lib.h>
#include "Icons.h"

// Full screen page of one menu entry: title, animated icon and a dot per entry
class MenuScreen {
    public:
        // isActive marks the mode that is running
        static void draw(U8G2 *display, const char *title, Icon icon, bool isActive, int index, int count, unsigned int frame) {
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
                case Icon::Rainbow:
                    Icons::drawRainbow(display, 64, 50, frame);
                    break;
                case Icon::Fish:
                    Icons::drawFish(display, 64, 36, frame);
                    break;
                case Icon::Night:
                    Icons::drawNight(display, 64, 37, frame);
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
};

#endif
