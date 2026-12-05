// =============================================================================
//  ProbeSnifferApp.h  -  Capture probe-request SSIDs (networks phones nearby
//                        are searching for). Logs uniques to /probes.log.
// =============================================================================
#pragma once
#include "core/App.h"
#include "ui/UI.h"
#include "core/Storage.h"
#include "WifiCommon.h"
extern "C" {
  #include "esp_wifi.h"
}

class ProbeSnifferApp : public App {
public:
    ProbeSnifferApp() { title = "Probe Sniff"; _self = this; }

    void onEnter() override {
        _n = 0; _logged = 0; _ch = 1; _lastSec = millis();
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
        uint32_t now = millis();
        if (now - _lastSec >= 1200) {
            _lastSec = now;
            _ch = (_ch % 13) + 1; WifiCtl::setChannel(_ch);
            // log any new uniques to flash (safe here, not in the rx callback)
            while (_logged < _n) { Storage::appendLine("/probes.log", _ssid[_logged]); _logged++; }
            markDirty();
        }
        return nullptr;
    }

    void draw() override {
        char hdr[26]; snprintf(hdr, sizeof(hdr), "Probes c%d (%d)", _ch, _n);
        UI::header(hdr);
        UI::list(_n, _sel, [this](int i){ return _ssid[i]; });
        UI::footer("Scroll", nullptr, "Back");
    }

private:
    static constexpr int MAXP = 60;

    static void cb(void* buf, wifi_promiscuous_pkt_type_t type) {
        if (!_self || type != WIFI_PKT_MGMT) return;
        auto* pkt = (wifi_promiscuous_pkt_t*)buf;
        const uint8_t* pl = pkt->payload;
        if (pl[0] != 0x40) return;                 // probe request
        uint8_t slen = pl[25];                      // SSID element length
        if (slen == 0 || slen > 32) return;         // skip broadcast/invalid
        char s[33];
        for (int i = 0; i < slen; ++i) {
            char c = pl[26 + i];
            s[i] = (c >= 32 && c < 127) ? c : '.';
        }
        s[slen] = 0;
        // dedup + add (runs in wifi task context; only memcpy/strcmp)
        for (int i = 0; i < _self->_n; ++i)
            if (strcmp(_self->_ssid[i], s) == 0) return;
        if (_self->_n < MAXP) strcpy(_self->_ssid[_self->_n++], s);
    }

    inline static ProbeSnifferApp* _self = nullptr;
    char _ssid[MAXP][33];
    volatile int _n = 0;
    int _sel = 0, _logged = 0;
    uint8_t _ch = 1;
    uint32_t _lastSec = 0;
};
