// =============================================================================
//  QRCodeApp.h  -  Show QR codes (project URL, WiFi join, etc). BtnB cycles.
// =============================================================================
#pragma once
#include "core/App.h"
#include "ui/UI.h"

class QRCodeApp : public App {
public:
    QRCodeApp() { title = "QR Code"; }

    App* tick(Btn b) override {
        if (b == Btn::Back) return BACK;
        if (b == Btn::Next || b == Btn::Select) { _sel = (_sel+1) % COUNT; markDirty(); }
        return nullptr;
    }

    void draw() override {
        const Palette& p = theme();
        UI::clear();
        UI::header(LABEL[_sel]);
        int sz = 100, x = (SCREEN_W - sz) / 2, y = UI::bodyTop() + 1;
        // QR needs a light background to scan; draw a white quiet-zone box
        M5.Display.fillRect(x - 4, y - 1, sz + 8, sz + 8, TFT_WHITE);
        M5.Display.qrcode(DATA[_sel], x, y + 2, sz, 5);
        M5.Display.setFont(&fonts::Font0);
        M5.Display.setTextDatum(bottom_center);
        M5.Display.setTextColor(p.textDim, p.bg);
        M5.Display.drawString("BtnB: next", SCREEN_W/2, SCREEN_H - 1);
        UI::footer(nullptr, nullptr, nullptr);
    }

private:
    static constexpr int COUNT = 3;
    static constexpr const char* LABEL[COUNT] =
        {"PhantomStick", "WiFi Join", "Rickroll"};
    static constexpr const char* DATA[COUNT] = {
        "https://github.com/Bas-Makes-Stuff/PhantomStick",
        "WIFI:T:nopass;S:PhantomStick;;",
        "https://youtu.be/dQw4w9WgXcQ"
    };
    int _sel = 0;
};
