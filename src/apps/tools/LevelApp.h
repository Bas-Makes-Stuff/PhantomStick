// =============================================================================
//  LevelApp.h  -  Bubble level using the onboard IMU (MPU6886).
// =============================================================================
#pragma once
#include "core/App.h"
#include "ui/UI.h"

class LevelApp : public App {
public:
    LevelApp() { title = "Level"; }

    App* tick(Btn b) override {
        if (b == Btn::Back) return BACK;
        if (millis() - _t > 60) {            // ~16 fps
            _t = millis();
            float ax, ay, az;
            if (M5.Imu.getAccel(&ax, &ay, &az)) { _ax = ax; _ay = ay; }
            markDirty();
        }
        return nullptr;
    }

    void draw() override {
        const Palette& p = theme();
        UI::header("Level");
        M5.Display.fillRect(0, UI::bodyTop(), SCREEN_W, UI::bodyHeight(), p.bg);

        int cx = SCREEN_W/2, cy = UI::bodyTop() + UI::bodyHeight()/2;
        int R = 42;
        // target rings + crosshair
        M5.Display.drawCircle(cx, cy, R, p.accent);
        M5.Display.drawCircle(cx, cy, 10, p.accentDim == p.bg ? p.accent : p.accentDim);
        M5.Display.drawFastHLine(cx - R, cy, 2*R, p.accentDim == p.bg ? p.accent : p.accentDim);
        M5.Display.drawFastVLine(cx, cy - R, 2*R, p.accentDim == p.bg ? p.accent : p.accentDim);

        // bubble position from tilt (clamped inside the ring)
        int bx = cx + (int)(_ax * 90.0f);
        int by = cy + (int)(_ay * 90.0f);
        int dx = bx - cx, dy = by - cy;
        float d = sqrtf(dx*dx + dy*dy);
        if (d > R - 6) { bx = cx + (int)(dx * (R-6) / d); by = cy + (int)(dy * (R-6) / d); }
        M5.Display.fillCircle(bx, by, 6, p.text);

        // angle readout
        M5.Display.setFont(&fonts::Font0);
        M5.Display.setTextSize(1);
        M5.Display.setTextDatum(top_left);
        M5.Display.setTextColor(p.text, p.bg);
        char s[24];
        snprintf(s, sizeof(s), "X:%+.0f", _ax * 90);
        M5.Display.drawString(s, 6, UI::bodyTop() + 4);
        snprintf(s, sizeof(s), "Y:%+.0f", _ay * 90);
        M5.Display.drawString(s, 6, UI::bodyTop() + 16);
        bool flat = fabs(_ax) < 0.04f && fabs(_ay) < 0.04f;
        M5.Display.setTextColor(flat ? p.good : p.textDim, p.bg);
        M5.Display.setTextDatum(top_right);
        M5.Display.drawString(flat ? "LEVEL" : "tilt", SCREEN_W - 6, UI::bodyTop() + 4);

        UI::footer("-", "-", "Back");
    }

private:
    uint32_t _t = 0;
    float _ax = 0, _ay = 0;
};
