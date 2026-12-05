// =============================================================================
//  WifiScanApp.h  -  Scan nearby access points and inspect them.
// =============================================================================
#pragma once
#include "core/App.h"
#include "ui/UI.h"
#include "WifiCommon.h"

class WifiScanApp : public App {
public:
    WifiScanApp() { title = "WiFi Scan"; }

    void onEnter() override { doScan(); }
    void onExit()  override { WifiCtl::stop(); }

    App* tick(Btn b) override {
        switch (b) {
            case Btn::Back:
                if (_detail) { _detail = false; markDirty(); return nullptr; }
                return BACK;
            case Btn::Next:
                if (_n) { _sel = (_sel + 1) % _n; markDirty(); }
                return nullptr;
            case Btn::Select:
                if (_n) { _detail = !_detail; markDirty(); }
                return nullptr;
            case Btn::Alt:
                doScan();
                return nullptr;
            default: return nullptr;
        }
    }

    void draw() override {
        if (_detail) { drawDetail(); return; }
        char hdr[24]; snprintf(hdr, sizeof(hdr), "WiFi Scan (%d)", _n);
        UI::header(hdr);
        UI::list(_n, _sel, [this](int i){
            static char row[40];
            snprintf(row, sizeof(row), "%.14s %ddBm c%d",
                     _ap[i].ssid, (int)_ap[i].rssi, _ap[i].channel);
            return (const char*)row;
        });
        UI::footer("Next", "Info", "Rescan");
    }

private:
    void doScan() {
        UI::banner("Scanning", "looking for APs...");
        _n   = WifiCtl::scan(_ap, MAX_SCAN_RESULTS);
        _sel = 0; _detail = false;
        // sort by RSSI (strongest first), simple insertion sort
        for (int i = 1; i < _n; ++i) {
            ApInfo key = _ap[i]; int j = i - 1;
            while (j >= 0 && _ap[j].rssi < key.rssi) { _ap[j+1] = _ap[j]; --j; }
            _ap[j+1] = key;
        }
        markDirty();
    }

    void drawDetail() {
        const ApInfo& a = _ap[_sel];
        const Palette& p = theme();
        UI::clear();
        UI::header("AP Details");
        M5.Display.setTextDatum(top_left);
        M5.Display.setTextSize(1);
        int y = UI::bodyTop() + 2;
        auto row = [&](const char* k, const String& v) {
            M5.Display.setTextColor(p.textDim, p.bg);
            M5.Display.drawString(k, 6, y);
            M5.Display.setTextColor(p.text, p.bg);
            M5.Display.drawString(v, 70, y);
            y += 14;
        };
        char mac[18];
        snprintf(mac, sizeof(mac), "%02X:%02X:%02X:%02X:%02X:%02X",
                 a.bssid[0],a.bssid[1],a.bssid[2],a.bssid[3],a.bssid[4],a.bssid[5]);
        row("SSID", a.ssid);
        row("BSSID", mac);
        row("Channel", String(a.channel));
        row("Signal", String((int)a.rssi) + " dBm");
        row("Security", WifiCtl::encName(a.enc));
        UI::footer("-", "List", "Back");
    }

    ApInfo _ap[MAX_SCAN_RESULTS];
    int    _n = 0, _sel = 0;
    bool   _detail = false;
};
