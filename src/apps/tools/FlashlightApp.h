// =============================================================================
//  FlashlightApp.h  -  Full-screen white light at max brightness.
//     BtnA cycles brightness levels, Back restores the UI brightness.
// =============================================================================
#pragma once
#include "core/App.h"
#include "ui/UI.h"
#include "core/Settings.h"

class FlashlightApp : public App {
public:
    FlashlightApp() { title = "Flashlight"; }

    void onEnter() override { apply(); }
    void onExit()  override { M5.Display.setBrightness(settings.brightness); }

    App* tick(Btn b) override {
        if (b == Btn::Back) return BACK;
        if (b == Btn::Select || b == Btn::Alt) {
            _level = (_level + 1) % 3;     // 100% -> 50% -> 15%
            apply(); markDirty();
        }
        return nullptr;
    }

    void draw() override {
        M5.Display.fillScreen(TFT_WHITE);
        M5.Display.setFont(&fonts::Font0);
        M5.Display.setTextSize(1);
        M5.Display.setTextColor(TFT_BLACK, TFT_WHITE);
        M5.Display.setTextDatum(bottom_center);
        const char* lv = _level == 0 ? "100%" : _level == 1 ? "50%" : "15%";
        M5.Display.drawString(lv, SCREEN_W/2, SCREEN_H - 2);
        M5.Display.setTextDatum(top_center);
        M5.Display.drawString("OK:level  <:back", SCREEN_W/2, 2);
    }

private:
    void apply() {
        static const uint8_t b[3] = {255, 128, 40};
        M5.Display.setBrightness(b[_level]);
    }
    int _level = 0;
};
