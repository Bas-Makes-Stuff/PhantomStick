// =============================================================================
//  I2CScanApp.h  -  Scan the Grove I2C bus for attached modules.
// =============================================================================
#pragma once
#include "core/App.h"
#include "ui/UI.h"
#include <Wire.h>

class I2CScanApp : public App {
public:
    I2CScanApp() { title = "I2C Scan"; }

    void onEnter() override { scan(); }

    App* tick(Btn b) override {
        if (b == Btn::Back) return BACK;
        if (b == Btn::Select || b == Btn::Alt) scan();
        if (b == Btn::Next && _n) { _sel = (_sel+1)%_n; markDirty(); }
        return nullptr;
    }

    void draw() override {
        char hdr[24]; snprintf(hdr, sizeof(hdr), "I2C Scan (%d)", _n);
        UI::header(hdr);
        UI::list(_n, _sel, [this](int i){ return _rows[i].c_str(); });
        UI::footer("Next", "Rescan", "Back");
        if (_n == 0) {
            const Palette& p = theme();
            M5.Display.setTextColor(p.textDim, p.bg);
            M5.Display.setTextDatum(bottom_center);
            M5.Display.drawString("Grove SDA32/SCL33", SCREEN_W/2, UI::bodyBottom());
        }
    }

private:
    void scan() {
        UI::banner("Scanning", "I2C bus...");
        Wire.begin(32, 33);
        _n = 0;
        for (uint8_t a = 1; a < 127 && _n < 40; ++a) {
            Wire.beginTransmission(a);
            if (Wire.endTransmission() == 0) {
                char r[32]; snprintf(r, sizeof(r), "0x%02X  %s", a, guess(a));
                _rows[_n++] = r;
            }
        }
        _sel = 0; markDirty();
    }

    static const char* guess(uint8_t a) {
        switch (a) {
            case 0x68: return "RTC/IMU";
            case 0x51: return "BM8563 RTC";
            case 0x34: case 0x35: return "AXP PMIC";
            case 0x38: return "FT touch";
            case 0x3C: return "SSD1306 OLED";
            case 0x76: case 0x77: return "BMP/BME";
            case 0x48: return "ADS1115";
            case 0x29: return "VL53/TCS";
            default:   return "";
        }
    }

    String _rows[40];
    int _n = 0, _sel = 0;
};
