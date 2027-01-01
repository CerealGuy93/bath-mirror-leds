#ifndef ClockScreen_H
#define ClockScreen_H

#include <U8g2lib.h>

// Full screen clock
class ClockScreen {
    public:
        static void draw(U8G2 *display, int hour, int minute, bool showColon) {
            char hours[4], minutes[4];
            snprintf(hours, sizeof(hours), "%d", hour);
            snprintf(minutes, sizeof(minutes), "%02d", minute);

            // moves a little every minute, so the picture does not burn into the OLED
            int x = 64 + minute % 5 * 3 - 6;
            int y = 48 + minute % 3 * 4 - 4;

            display->clearBuffer();
            display->setFont(u8g2_font_logisoso32_tn);
            display->drawUTF8(x - 5 - display->getUTF8Width(hours), y, hours);
            display->drawUTF8(x + 6, y, minutes);

            if (showColon) {
                display->drawBox(x - 2, y - 23, 4, 4);
                display->drawBox(x - 2, y - 11, 4, 4);
            }

            display->sendBuffer();
        }
};

#endif
