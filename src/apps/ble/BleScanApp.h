// =============================================================================
//  BleScanApp.h  -  Scan for nearby BLE advertisers and list them.
// =============================================================================
#pragma once
#include "core/App.h"
#include "ui/UI.h"
#include <NimBLEDevice.h>

class BleScanApp : public App {
public:
    BleScanApp() { title = "BLE Scan"; }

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
        char hdr[24]; snprintf(hdr, sizeof(hdr), "BLE Scan (%d)", _n);
        UI::header(hdr);
        UI::list(_n, _sel, [this](int i){ return _rows[i].c_str(); });
        UI::footer("Next", "Rescan", "Back");
    }

private:
    void doScan() {
        UI::banner("Scanning", "BLE devices...");
        NimBLEDevice::init("");
        NimBLEScan* s = NimBLEDevice::getScan();
        s->setActiveScan(true);
        s->setInterval(100);
        s->setWindow(99);
        NimBLEScanResults res = s->start(4, false);
        _n = 0;
        for (int i = 0; i < (int)res.getCount() && _n < MAX_SCAN_RESULTS; ++i) {
            NimBLEAdvertisedDevice d = res.getDevice(i);
            String name = d.haveName() ? d.getName().c_str() : "<no name>";
            char row[48];
            snprintf(row, sizeof(row), "%ddB %.20s", d.getRSSI(), name.c_str());
            _rows[_n++] = row;
        }
        s->clearResults();
        NimBLEDevice::deinit(true);
        _sel = 0;
        markDirty();
    }

    String _rows[MAX_SCAN_RESULTS];
    int    _n = 0, _sel = 0;
};
