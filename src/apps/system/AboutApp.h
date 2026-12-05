// =============================================================================
//  AboutApp.h  -  Credits + responsible-use note.
// =============================================================================
#pragma once
#include "core/App.h"
#include "ui/UI.h"
#include "ui/Icons.h"

class AboutApp : public App {
public:
    AboutApp() { title = "About"; }

    App* tick(Btn b) override { return (b == Btn::Back) ? BACK : nullptr; }

    void draw() override {
        const Palette& p = theme();
        UI::header("About");
        M5.Display.fillRect(0, UI::bodyTop(), SCREEN_W, UI::bodyHeight(), p.bg);
        Icons::mascot(28, UI::bodyTop() + 44, p.text, p.bg, false);
        M5.Display.setFont(&fonts::Font0);
        M5.Display.setTextSize(1);
        M5.Display.setTextDatum(top_left);
        int x = 52, y = UI::bodyTop() + 4;
        M5.Display.setTextColor(p.text, p.bg);
        M5.Display.drawString(FW_NAME " v" FW_VERSION, x, y); y += 14;
        M5.Display.setTextColor(p.textDim, p.bg);
        M5.Display.drawString("M5StickC Plus2", x, y); y += 12;
        M5.Display.drawString("WiFi / BLE / IR", x, y); y += 16;
        M5.Display.setTextColor(p.text, p.bg);
        M5.Display.drawString("Use only on gear", x, y); y += 11;
        M5.Display.drawString("you own or are", x, y); y += 11;
        M5.Display.drawString("allowed to test.", x, y);
        UI::footer("-", "-", "Back");
    }
};
