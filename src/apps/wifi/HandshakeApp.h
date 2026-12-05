// =============================================================================
//  HandshakeApp.h  -  Detect WPA EAPOL (4-way handshake) frames in the air and
//     log the AP BSSIDs seen. Pair with Deauth to force clients to reconnect.
//     (Detection + logging; not a full hashcat export.)
// =============================================================================
#pragma once
#include "core/App.h"
#include "ui/UI.h"
#include "core/Storage.h"
#include "WifiCommon.h"
extern "C" {
  #include "esp_wifi.h"
}

class HandshakeApp : public App {
public:
    HandshakeApp() { title = "Handshake"; _self = this; }

    void onEnter() override {
        _eapol = 0; _ch = 1; _lastSec = millis(); _logged = 0; _n = 0;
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
        if (b == Btn::Select || b == Btn::Alt) { _hop = !_hop; markDirty(); }
        uint32_t now = millis();
        if (now - _lastSec >= 1000) {
            _lastSec = now;
            if (_hop) { _ch = (_ch % 13) + 1; WifiCtl::setChannel(_ch); }
            while (_logged < _n) { Storage::appendLine("/eapol.log", _bssid[_logged]); _logged++; }
            markDirty();
        }
        return nullptr;
    }

    void draw() override {
        const Palette& p = theme();
        char hdr[26]; snprintf(hdr, sizeof(hdr), "Handshake c%d%s", _ch, _hop?"~":"");
        UI::header(hdr);
        M5.Display.fillRect(0, UI::bodyTop(), SCREEN_W, UI::bodyHeight(), p.bg);
        M5.Display.setFont(&fonts::Font0);
        M5.Display.setTextDatum(middle_center);
        bool got = _eapol > 0;
        M5.Display.setTextColor(got ? (p.good==p.bg?p.text:p.good) : p.textDim, p.bg);
        M5.Display.setTextSize(2);
        M5.Display.drawString(got ? "EAPOL!" : "listening", SCREEN_W/2, UI::bodyTop()+22);
        M5.Display.setTextSize(1);
        M5.Display.setTextColor(p.text, p.bg);
        char s[32]; snprintf(s, sizeof(s), "frames:%lu  APs:%d", (unsigned long)_eapol, _n);
        M5.Display.drawString(s, SCREEN_W/2, UI::bodyTop()+52);
        M5.Display.setTextColor(p.textDim, p.bg);
        M5.Display.drawString("tip: deauth to speed up", SCREEN_W/2, UI::bodyTop()+68);
        UI::footer(nullptr, _hop?"Lock":"Hop", "Back");
    }

private:
    static constexpr int MAXB = 40;

    static void cb(void* buf, wifi_promiscuous_pkt_type_t type) {
        if (!_self || type != WIFI_PKT_DATA) return;
        auto* pkt = (wifi_promiscuous_pkt_t*)buf;
        const uint8_t* pl = pkt->payload;
        uint8_t fc = pl[0];
        if (((fc >> 2) & 3) != 2) return;           // must be a data frame
        int hdr = 24;
        if ((fc >> 4) & 0x08) hdr += 2;             // QoS data has 2 extra bytes
        // LLC/SNAP + EAPOL ethertype 0x888E
        if (pl[hdr]!=0xAA || pl[hdr+1]!=0xAA || pl[hdr+6]!=0x88 || pl[hdr+7]!=0x8E) return;
        _self->_eapol++;
        const uint8_t* b = pl + 16;                 // addr3 (BSSID in most cases)
        char mac[18];
        snprintf(mac, sizeof(mac), "%02X:%02X:%02X:%02X:%02X:%02X",
                 b[0],b[1],b[2],b[3],b[4],b[5]);
        for (int i = 0; i < _self->_n; ++i)
            if (strcmp(_self->_bssid[i], mac) == 0) return;
        if (_self->_n < MAXB) strcpy(_self->_bssid[_self->_n++], mac);
    }

    inline static HandshakeApp* _self = nullptr;
    char _bssid[MAXB][18];
    volatile uint32_t _eapol = 0;
    volatile int _n = 0;
    int _logged = 0;
    uint8_t _ch = 1;
    bool _hop = true;
    uint32_t _lastSec = 0;
};
