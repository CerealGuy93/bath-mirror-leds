#ifndef UpdateScreen_H
#define UpdateScreen_H

#include <U8g2lib.h>

// Progress of a firmware update
class UpdateScreen {
    public:
        // percent -1 means that the update failed
        static void draw(U8G2 *display, int percent) {
            display->clearBuffer();

            display->setFont(u8g2_font_helvB12_tf);
            drawCentered(display, 18, "Update");

            display->setFont(u8g2_font_6x10_mf);
            if (percent < 0) {
                drawCentered(display, 38, "Fehlgeschlagen");
            } else {
                drawCentered(display, 38, "Nicht ausstecken");
                display->drawRFrame(0, 53, 128, 11, 3);
                int width = 124 * percent / 100;
                if (width > 0)
                    display->drawBox(2, 55, width, 7);
            }

            display->sendBuffer();
        }

    private:
        static void drawCentered(U8G2 *display, int y, const char *text) {
            display->drawUTF8(64 - display->getUTF8Width(text) / 2, y, text);
        }
};

#endif
