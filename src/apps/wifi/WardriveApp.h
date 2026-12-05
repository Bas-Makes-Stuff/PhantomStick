// =============================================================================
//  WardriveApp.h  -  Continuously scan APs and log new ones to /wardrive.log.
//     (Add a Grove GPS later to geotag; for now it logs SSID/BSSID/ch/RSSI.)
// =============================================================================
#pragma once
#include "core/App.h"
#include "ui/UI.h"
#include "core/Storage.h"
#include "WifiCommon.h"

class WardriveApp : public App {
public:
    WardriveApp() { title = "Wardrive"; }

    void onExit() override { WifiCtl::stop(); }

    App* tick(Btn b) override {
        if (b == Btn::Back) return BACK;
        if (b == Btn::Select || b == Btn::Alt) { _run = !_run; markDirty(); }
        if (_run && millis() - _t > 3000) { _t = millis(); sweep(); }
        return nullptr;
    }

    void draw() override {
        const Palette& p = theme();
        UI::header("Wardrive");
        M5.Display.fillRect(0, UI::bodyTop(), SCREEN_W, UI::bodyHeight(), p.bg);
        M5.Display.setFont(&fonts::Font0);
        M5.Display.setTextDatum(middle_center);
        M5.Display.setTextColor(_run ? (p.good==p.bg?p.text:p.good) : p.textDim, p.bg);
        M5.Display.setTextSize(2);
        M5.Display.drawString(_run ? "LOGGING" : "paused", SCREEN_W/2, UI::bodyTop()+22);
        M5.Display.setTextSize(1);
        M5.Display.setTextColor(p.text, p.bg);
        char s[32]; snprintf(s, sizeof(s), "unique logged: %d", _logged);
        M5.Display.drawString(s, SCREEN_W/2, UI::bodyTop()+52);
        snprintf(s, sizeof(s), "last sweep: %d APs", _lastSeen);
        M5.Display.setTextColor(p.textDim, p.bg);
        M5.Display.drawString(s, SCREEN_W/2, UI::bodyTop()+68);
        UI::footer(nullptr, _run ? "Pause" : "Start", "Back");
    }

private:
    void sweep() {
        _lastSeen = WifiCtl::scan(_ap, MAX_SCAN_RESULTS);
        for (int i = 0; i < _lastSeen; ++i) {
            if (seen(_ap[i].bssid)) continue;
            remember(_ap[i].bssid);
            char mac[18];
            snprintf(mac, sizeof(mac), "%02X:%02X:%02X:%02X:%02X:%02X",
                     _ap[i].bssid[0],_ap[i].bssid[1],_ap[i].bssid[2],
                     _ap[i].bssid[3],_ap[i].bssid[4],_ap[i].bssid[5]);
            Storage::appendLine("/wardrive.log",
                String(mac) + "," + _ap[i].ssid + ",c" + _ap[i].channel +
                "," + (int)_ap[i].rssi + "dBm");
            _logged++;
        }
        markDirty();
    }

    bool seen(const uint8_t* b) {
        for (int i = 0; i < _seenN; ++i)
            if (memcmp(_seen[i], b, 6) == 0) return true;
        return false;
    }
    void remember(const uint8_t* b) {
        if (_seenN < SEEN_MAX) memcpy(_seen[_seenN++], b, 6);
        else memcpy(_seen[esp_random()%SEEN_MAX], b, 6);   // ring-ish evict
    }

    static constexpr int SEEN_MAX = 200;
    ApInfo  _ap[MAX_SCAN_RESULTS];
    uint8_t _seen[SEEN_MAX][6];
    int _seenN = 0, _logged = 0, _lastSeen = 0;
    bool _run = false;
    uint32_t _t = 0;
};
