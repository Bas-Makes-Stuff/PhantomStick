// =============================================================================
//  AirTagScanApp.h  -  Detect nearby trackers: Apple Find My (AirTag),
//                      Tile, Samsung SmartTag. Defensive "am I being followed".
// =============================================================================
#pragma once
#include "core/App.h"
#include "ui/UI.h"
#include <NimBLEDevice.h>

class AirTagScanApp : public App {
public:
    AirTagScanApp() { title = "Tracker Scan"; }

    void onEnter() override { doScan(); }

    App* tick(Btn b) override {
        switch (b) {
            case Btn::Back:   return BACK;
            case Btn::Next:   if (_n){ _sel=(_sel+1)%_n; markDirty(); } return nullptr;
            case Btn::Alt:
            case Btn::Select: doScan(); return nullptr;
            default: return nullptr;
        }
    }

    void draw() override {
        char hdr[28]; snprintf(hdr, sizeof(hdr), "Trackers (%d)", _n);
        UI::header(hdr);
        UI::list(_n, _sel, [this](int i){ return _rows[i].c_str(); });
        UI::footer("Next", "Rescan", "Back");
        if (_n == 0) {
            const Palette& p = theme();
            M5.Display.setTextColor(p.good==p.bg?p.text:p.good, p.bg);
            M5.Display.setTextDatum(bottom_center);
            M5.Display.drawString("none nearby - clear", SCREEN_W/2, UI::bodyBottom());
        }
    }

private:
    void doScan() {
        UI::banner("Scanning", "trackers...");
        NimBLEDevice::init("");
        NimBLEScan* s = NimBLEDevice::getScan();
        s->setActiveScan(true); s->setInterval(100); s->setWindow(99);
        NimBLEScanResults res = s->start(5, false);
        _n = 0;
        for (int i = 0; i < (int)res.getCount() && _n < MAX; ++i) {
            NimBLEAdvertisedDevice d = res.getDevice(i);
            const char* kind = classify(d);
            if (!kind) continue;
            char row[48];
            snprintf(row, sizeof(row), "%s %ddB", kind, d.getRSSI());
            _rows[_n++] = row;
        }
        s->clearResults();
        NimBLEDevice::deinit(true);
        _sel = 0; markDirty();
    }

    static const char* classify(NimBLEAdvertisedDevice& d) {
        std::string m = d.getManufacturerData();
        if (m.size() >= 3 && (uint8_t)m[0]==0x4C && (uint8_t)m[1]==0x00) {
            if ((uint8_t)m[2] == 0x12) return "AirTag/FindMy";
        }
        if (d.isAdvertisingService(NimBLEUUID((uint16_t)0xFD5A))) return "Samsung SmartTag";
        if (d.isAdvertisingService(NimBLEUUID((uint16_t)0xFEED))) return "Tile";
        if (d.isAdvertisingService(NimBLEUUID((uint16_t)0xFEEC))) return "Tile";
        if (m.size() >= 2 && (uint8_t)m[0]==0x75 && (uint8_t)m[1]==0x00
            && d.isAdvertisingService(NimBLEUUID((uint16_t)0xFD5A))) return "SmartTag";
        return nullptr;
    }

    static constexpr int MAX = 40;
    String _rows[MAX];
    int _n = 0, _sel = 0;
};
