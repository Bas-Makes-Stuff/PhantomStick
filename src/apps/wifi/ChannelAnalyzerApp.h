// =============================================================================
//  ChannelAnalyzerApp.h  -  Live 2.4GHz channel congestion histogram.
//     Hops 1-13 with a short dwell, bars show either packet rate or average
//     RSSI per channel from the last completed sweep.
// =============================================================================
#pragma once
#include "core/App.h"
#include "ui/UI.h"
#include "WifiCommon.h"
extern "C" {
  #include "esp_wifi.h"
}

class ChannelAnalyzerApp : public App {
public:
    ChannelAnalyzerApp() { title = "Channel Analyzer"; _self = this; }

    void onEnter() override {
        clearCounters();
        memset(_lastCount, 0, sizeof(_lastCount));
        for (auto& r : _lastRssi) r = -100;
        _ch = 1; _tHop = millis();
        WifiCtl::beginRaw(_ch);
        esp_wifi_set_promiscuous_rx_cb(&cb);
        markDirty();
    }
    void onExit() override { esp_wifi_set_promiscuous_rx_cb(nullptr); WifiCtl::stop(); }

    App* tick(Btn b) override {
        if (b == Btn::Back) return BACK;
        if (b == Btn::Select || b == Btn::Alt) { _rssiMode = !_rssiMode; markDirty(); }
        uint32_t now = millis();
        if (now - _tHop >= 220) {
            _tHop = now;
            _lastCount[_ch-1] = _count[_ch-1];
            _lastRssi[_ch-1]  = _rssiN[_ch-1] ? (int32_t)(_rssiSum[_ch-1] / (int32_t)_rssiN[_ch-1]) : -100;
            _ch++;
            if (_ch > 13) { _ch = 1; clearCounters(); }
            WifiCtl::setChannel(_ch);
            markDirty();
        }
        return nullptr;
    }

    void draw() override {
        const Palette& p = theme();
        char hdr[24]; snprintf(hdr, sizeof(hdr), "Channels: %s", _rssiMode ? "RSSI" : "busy");
        UI::header(hdr);
        M5.Display.fillRect(0, UI::bodyTop(), SCREEN_W, UI::bodyHeight(), p.bg);

        int gx = 10, gw = SCREEN_W - 20, gy = UI::bodyBottom() - 14, gh = UI::bodyHeight() - 18;
        int bw = gw / 13;

        int32_t mx = 1;
        for (int i = 0; i < 13; ++i) {
            int32_t v = _rssiMode ? (_lastRssi[i] + 100) : (int32_t)_lastCount[i];
            if (v > mx) mx = v;
        }
        M5.Display.setFont(&fonts::Font0); M5.Display.setTextSize(1);
        M5.Display.setTextDatum(top_center);
        for (int i = 0; i < 13; ++i) {
            int32_t v = _rssiMode ? (_lastRssi[i] + 100) : (int32_t)_lastCount[i];
            if (v < 0) v = 0;
            int bh = (int)((int64_t)v * gh / mx);
            int bx = gx + i * bw;
            uint16_t c = (i + 1 == _ch) ? (p.warn == p.bg ? p.text : p.warn) : p.accent;
            M5.Display.fillRect(bx + 1, gy - bh, bw - 2, bh, c);
            char l[3]; snprintf(l, sizeof(l), "%d", i + 1);
            M5.Display.setTextColor(p.textDim, p.bg);
            M5.Display.drawString(l, bx + bw/2, gy + 4);
        }
        UI::footer(nullptr, _rssiMode ? "Mode:RSSI" : "Mode:Busy", "Back");
    }

private:
    void clearCounters() {
        for (int i = 0; i < 13; ++i) { _count[i] = 0; _rssiSum[i] = 0; _rssiN[i] = 0; }
    }

    static void cb(void* buf, wifi_promiscuous_pkt_type_t type) {
        if (!_self) return;
        auto* pkt = (wifi_promiscuous_pkt_t*)buf;
        int ch = _self->_ch;
        if (ch < 1 || ch > 13) return;
        _self->_count[ch-1]++;
        _self->_rssiSum[ch-1] += pkt->rx_ctrl.rssi;
        _self->_rssiN[ch-1]++;
    }

    inline static ChannelAnalyzerApp* _self = nullptr;
    volatile uint32_t _count[13];
    volatile int32_t  _rssiSum[13];
    volatile uint32_t _rssiN[13];
    uint32_t _lastCount[13];
    int32_t  _lastRssi[13];
    uint8_t  _ch = 1;
    bool     _rssiMode = false;
    uint32_t _tHop = 0;
};
