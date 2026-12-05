// =============================================================================
//  StationScanApp.h  -  Sniff nearby client stations (devices) by their MACs.
//     Captures transmitter MACs from probe-requests and to-AP data frames.
// =============================================================================
#pragma once
#include "core/App.h"
#include "ui/UI.h"
#include "WifiCommon.h"
extern "C" {
  #include "esp_wifi.h"
}

class StationScanApp : public App {
public:
    StationScanApp() { title = "Stations"; _self = this; }

    void onEnter() override {
        _n = 0; _ch = 1; _lastSec = millis();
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
        if (b == Btn::Next && _n) { _sel = (_sel+1)%_n; markDirty(); }
        if (b == Btn::Select || b == Btn::Alt) _hop = !_hop;
        uint32_t now = millis();
        if (now - _lastSec >= 1200) {
            _lastSec = now;
            if (_hop) { _ch = (_ch % 13) + 1; WifiCtl::setChannel(_ch); }
            markDirty();
        }
        return nullptr;
    }

    void draw() override {
        char hdr[28]; snprintf(hdr, sizeof(hdr), "Stations c%d (%d)", _ch, _n);
        UI::header(hdr);
        UI::list(_n, _sel, [this](int i){
            static char r[40];
            snprintf(r, sizeof(r), "%s %ddB", _mac[i], _rssi[i]);
            return (const char*)r;
        });
        UI::footer("Scroll", _hop?"Lock":"Hop", "Back");
    }

private:
    static constexpr int MAXS = 60;

    static void cb(void* buf, wifi_promiscuous_pkt_type_t type) {
        if (!_self) return;
        auto* pkt = (wifi_promiscuous_pkt_t*)buf;
        const uint8_t* pl = pkt->payload;
        uint8_t fc = pl[0];
        uint8_t ty = (fc >> 2) & 3;
        bool toDS = pl[1] & 0x01, fromDS = pl[1] & 0x02;
        const uint8_t* sta = nullptr;
        if (fc == 0x40) sta = pl + 10;              // probe request -> addr2
        else if (ty == 2 && toDS && !fromDS) sta = pl + 10; // station -> AP
        if (!sta) return;
        if ((sta[0] & 0x01)) return;                // skip multicast/broadcast
        char mac[18];
        snprintf(mac, sizeof(mac), "%02X:%02X:%02X:%02X:%02X:%02X",
                 sta[0],sta[1],sta[2],sta[3],sta[4],sta[5]);
        for (int i = 0; i < _self->_n; ++i)
            if (strcmp(_self->_mac[i], mac) == 0) { _self->_rssi[i] = pkt->rx_ctrl.rssi; return; }
        if (_self->_n < MAXS) {
            strcpy(_self->_mac[_self->_n], mac);
            _self->_rssi[_self->_n] = pkt->rx_ctrl.rssi;
            _self->_n++;
        }
    }

    inline static StationScanApp* _self = nullptr;
    char _mac[MAXS][18];
    int  _rssi[MAXS];
    volatile int _n = 0;
    int _sel = 0;
    uint8_t _ch = 1;
    bool _hop = true;
    uint32_t _lastSec = 0;
};
