// =============================================================================
//  DeauthDetectorApp.h  -  Passively detect deauth/disassoc floods in the air.
// =============================================================================
#pragma once
#include "core/App.h"
#include "ui/UI.h"
#include "WifiCommon.h"
extern "C" {
  #include "esp_wifi.h"
}

class DeauthDetectorApp : public App {
public:
    DeauthDetectorApp() { title = "Deauth Mon"; _self = this; }

    void onEnter() override {
        _deauth = _disassoc = 0; _ch = 1; _lastSec = millis(); _rate = 0; _last = 0;
        WifiCtl::beginRaw(_ch);
        esp_wifi_set_promiscuous_rx_cb(&cb);
        markDirty();
    }
    void onExit() override {
        esp_wifi_set_promiscuous_rx_cb(nullptr);
        WifiCtl::stop();
    }

    App* tick(Btn b) override {
        if (b == Btn::Back) return BACK;
        uint32_t now = millis();
        if (now - _lastSec >= 1000) {
            _lastSec = now;
            _rate = (_deauth + _disassoc) - _last; _last = _deauth + _disassoc;
            _ch = (_ch % 13) + 1; WifiCtl::setChannel(_ch);
            if (_rate > 0 && settings.sound) M5.Speaker.tone(2000, 40);
            markDirty();
        }
        return nullptr;
    }

    void draw() override {
        const Palette& p = theme();
        char hdr[24]; snprintf(hdr, sizeof(hdr), "Deauth Mon c%d", _ch);
        UI::header(hdr);
        M5.Display.fillRect(0, UI::bodyTop(), SCREEN_W, UI::bodyHeight(), p.bg);
        bool alert = _rate > 0;
        M5.Display.setTextDatum(middle_center);
        M5.Display.setFont(&fonts::Font0);
        M5.Display.setTextColor(alert ? (p.warn==p.bg?p.text:p.warn) : p.textDim, p.bg);
        M5.Display.setTextSize(2);
        M5.Display.drawString(alert ? "! ATTACK !" : "clear", SCREEN_W/2, UI::bodyTop()+22);
        M5.Display.setTextSize(1);
        M5.Display.setTextColor(p.text, p.bg);
        char s[40];
        snprintf(s, sizeof(s), "deauth:%lu  dis:%lu",
                 (unsigned long)_deauth, (unsigned long)_disassoc);
        M5.Display.drawString(s, SCREEN_W/2, UI::bodyTop()+50);
        snprintf(s, sizeof(s), "%lu /s", (unsigned long)_rate);
        M5.Display.drawString(s, SCREEN_W/2, UI::bodyTop()+66);
        UI::footer(nullptr, nullptr, "Back");
    }

private:
    static void cb(void* buf, wifi_promiscuous_pkt_type_t type) {
        if (!_self || type != WIFI_PKT_MGMT) return;
        auto* pkt = (wifi_promiscuous_pkt_t*)buf;
        uint8_t fc = pkt->payload[0];
        if (fc == 0xC0) _self->_deauth++;
        else if (fc == 0xA0) _self->_disassoc++;
    }

    inline static DeauthDetectorApp* _self = nullptr;
    volatile uint32_t _deauth = 0, _disassoc = 0;
    uint32_t _last = 0, _rate = 0, _lastSec = 0;
    uint8_t _ch = 1;
};
