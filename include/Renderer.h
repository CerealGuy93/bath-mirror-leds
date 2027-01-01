#ifndef Renderer_H
#define Renderer_H

#include <U8g2lib.h>
#include <vector>
#include "MenuScreen.h"
#include "BrushScreen.h"
#include "ClockScreen.h"
#include "UpdateScreen.h"

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

class MenuEntry {
    public:

    void(*callback)();
    const char *id; // identifies the entity in Home Assistant, keep it stable
    const char *text;
    Icon icon;

    MenuEntry(const char *id, const char *text, void(*callback)(), Icon icon) {
        this->id = id;
        this->text = text;
        this->callback = callback;
        this->icon = icon;
    }
};

class Renderer {
    public:
    Renderer(U8G2 *display, std::vector<MenuEntry> entries) {
        this->display = display;
        this->entries = entries;

        this->currentMenuMax = entries.size();
    }

    void setup() {
        this->display->begin();

        this->render();
    }

    // active is the entry that is running, -1 if none
    void render(int active = -1, unsigned int frame = 0) {
        auto &item = entries[menuState];
        MenuScreen::draw(display, item.text, item.icon, menuState == active, menuState, currentMenuMax, frame);
    }

    void renderBrushing(int remaining, int total, unsigned int frame) {
        BrushScreen::draw(display, remaining, total, frame);
    }

    void renderClock(int hour, int minute, bool showColon) {
        ClockScreen::draw(display, hour, minute, showColon);
    }

    void renderUpdate(int percent) {
        UpdateScreen::draw(display, percent);
    }

    void setPower(bool on) {
        this->display->setPowerSave(on ? 0 : 1);
    }

    void nextEntry() {
        this->menuState++;

        if (this->menuState >= this->currentMenuMax)
            this->menuState = 0;
    }

    int getSelected() const {
        return this->menuState;
    }

    void select() {
        auto target = entries[menuState];
        target.callback();
    }

    void selectEntry(int index) {
        if (index < 0 || index >= this->currentMenuMax)
            return;

        this->menuState = index;
        this->render(index);
        this->select();
    }

    // Only changes the shown page
    void showEntry(int index) {
        this->menuState = index;
    }

    private:
    U8G2 *display;
    std::vector<MenuEntry> entries;
    int menuState = 0;
    int currentMenuMax = 0;
};

#endif
