// =============================================================================
//  HelpApp.h  -  Explains the 3-button control scheme.
// =============================================================================
#pragma once
#include "core/App.h"
#include "ui/UI.h"

class HelpApp : public App {
public:
    HelpApp() { title = "Controls"; }

    App* tick(Btn b) override { return (b == Btn::Back) ? BACK : nullptr; }

    void draw() override {
        const Palette& p = theme();
        UI::header("Controls");
        M5.Display.fillRect(0, UI::bodyTop(), SCREEN_W, UI::bodyHeight(), p.bg);
        M5.Display.setFont(&fonts::Font0);
        M5.Display.setTextSize(1);
        M5.Display.setTextDatum(top_left);
        int y = UI::bodyTop() + 3;
        auto row = [&](const char* btn, const char* what) {
            M5.Display.setTextColor(p.accent == p.bg ? p.text : p.accent, p.bg);
            M5.Display.drawString(btn, 6, y);
            M5.Display.setTextColor(p.text, p.bg);
            M5.Display.drawString(what, 92, y);
            y += 15;
        };
        row("BtnB (side)", "Down / Next");
        row("BtnA (front)", "OK / Select");
        row("Hold BtnA", "Up / Back-opt");
        row("Power tap", "Back");
        M5.Display.setTextColor(p.textDim, p.bg);
        M5.Display.drawString("In tools: OK starts/stops.", 6, y + 2);
        UI::footer(nullptr, nullptr, "Back");
    }
};
