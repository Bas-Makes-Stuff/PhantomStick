// =============================================================================
//  BeaconSpamApp.h  -  Flood the air with beacon frames (fake SSIDs).
//     BtnB cycles the SSID source, BtnA(hold) starts/stops the flood.
// =============================================================================
#pragma once
#include "core/App.h"
#include "ui/UI.h"
#include "WifiCommon.h"

class BeaconSpamApp : public App {
public:
    BeaconSpamApp() { title = "Beacon Spam"; }

    void onExit() override { if (_run) stop(); }

    App* tick(Btn b) override {
        switch (b) {
            case Btn::Back:   return BACK;
            case Btn::Next:   _mode = (_mode + 1) % MODES; markDirty(); return nullptr;
            case Btn::Alt:
            case Btn::Select: _run ? stop() : start(); markDirty(); return nullptr;
            default: break;
        }
        if (_run) blast();
        return nullptr;
    }

    void draw() override {
        const Palette& p = theme();
        UI::header("Beacon Spam");
        M5.Display.fillRect(0, UI::bodyTop(), SCREEN_W, UI::bodyHeight(), p.bg);
        M5.Display.setTextDatum(middle_center);
        M5.Display.setTextSize(1);
        M5.Display.setTextColor(p.textDim, p.bg);
        M5.Display.drawString("Source:", SCREEN_W/2, UI::bodyTop()+14);
        M5.Display.setTextColor(p.accent, p.bg);
        M5.Display.setTextSize(2);
        M5.Display.drawString(MODE_NAME[_mode], SCREEN_W/2, UI::bodyTop()+36);
        M5.Display.setTextSize(1);
        if (_run) {
            M5.Display.setTextColor(p.warn, p.bg);
            char s[28]; snprintf(s, sizeof(s), ">> %lu frames", (unsigned long)_sent);
            M5.Display.drawString(s, SCREEN_W/2, UI::bodyTop()+62);
        } else {
            M5.Display.setTextColor(p.textDim, p.bg);
            M5.Display.drawString("idle", SCREEN_W/2, UI::bodyTop()+62);
        }
        UI::footer("Source", _run ? "Stop" : "Start", "Back");
    }

private:
    static constexpr int MODES = 3;
    static constexpr const char* MODE_NAME[MODES] = {"Random", "Funny", "Rickroll"};

    void start() { WifiCtl::beginRaw(1); _run = true; _sent = 0; _ch = 1; }
    void stop()  { WifiCtl::stop(); _run = false; }

    const char* pickSsid(char* tmp) {
        static const char* funny[] = {
            "FBI Surveillance Van", "Mom Use This One", "Pretty Fly 4 WiFi",
            "Loading...", "Virus.exe", "Hide Yo Kids Hide Yo WiFi",
            "It Hurts When IP", "The Promised LAN", "Drop It Like Its Hotspot"};
        static const char* rick[] = {
            "Never Gonna Give U Up", "Never Gonna Let U Down",
            "Never Gonna Run Around", "And Desert You",
            "Never Gonna Make U Cry", "Never Gonna Say Goodbye"};
        if (_mode == 1) return funny[esp_random() % (sizeof(funny)/sizeof(*funny))];
        if (_mode == 2) return rick [esp_random() % (sizeof(rick) /sizeof(*rick))];
        int len = 6 + esp_random() % 10;
        const char* cs = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
        for (int i = 0; i < len; ++i) tmp[i] = cs[esp_random() % 62];
        tmp[len] = 0;
        return tmp;
    }

    void blast() {
        uint8_t frame[128];
        char tmp[20];
        for (int i = 0; i < 8; ++i) {
            uint8_t mac[6] = {0x24, 0x02, 0x04,
                              (uint8_t)esp_random(), (uint8_t)esp_random(),
                              (uint8_t)esp_random()};
            int len = WifiCtl::buildBeacon(frame, pickSsid(tmp), mac, _ch);
            if (WifiCtl::send(frame, len)) ++_sent;
        }
        _ch = (_ch % 11) + 1;
        WifiCtl::setChannel(_ch);
        if ((_sent & 0x3F) == 0) markDirty();
    }

    int      _mode = 1;
    bool     _run  = false;
    uint32_t _sent = 0;
    uint8_t  _ch   = 1;
};
