// =============================================================================
//  SystemInfoApp.h  -  Device / battery / memory information.
// =============================================================================
#pragma once
#include "core/App.h"
#include "ui/UI.h"
#include <WiFi.h>
#include <esp_system.h>

class SystemInfoApp : public App {
public:
    SystemInfoApp() { title = "Device Info"; }

    App* tick(Btn b) override {
        if (b == Btn::Back) return BACK;
        if (millis() - _t > 1000) { _t = millis(); markDirty(); }
        return nullptr;
    }

    void draw() override {
        const Palette& p = theme();
        UI::header("Device Info");
        M5.Display.fillRect(0, UI::bodyTop(), SCREEN_W, UI::bodyHeight(), p.bg);
        M5.Display.setFont(&fonts::Font0);
        M5.Display.setTextSize(1);
        M5.Display.setTextDatum(top_left);
        int y = UI::bodyTop() + 2;
        auto row = [&](const char* k, const String& v) {
            M5.Display.setTextColor(p.textDim, p.bg);
            M5.Display.drawString(k, 6, y);
            M5.Display.setTextColor(p.text, p.bg);
            M5.Display.drawString(v, 86, y);
            y += 13;
        };
        row("Firmware", String(FW_NAME) + " " + FW_VERSION);
        row("Chip", ESP.getChipModel());
        row("CPU", String(ESP.getCpuFreqMHz()) + " MHz");
        row("Free RAM", String(ESP.getFreeHeap() / 1024) + " KB");
        row("Flash", String(ESP.getFlashChipSize() / (1024*1024)) + " MB");
        int lvl = M5.Power.getBatteryLevel();
        float v = M5.Power.getBatteryVoltage() / 1000.0f;
        row("Battery", String(lvl) + "%  " + String(v, 2) + "V");
        row("MAC", WiFi.macAddress());
        UI::footer("-", "-", "Back");
    }

private:
    uint32_t _t = 0;
};
