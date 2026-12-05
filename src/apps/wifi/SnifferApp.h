// =============================================================================
//  SnifferApp.h  -  Promiscuous packet monitor with channel hopping.
//     Shows live packet rate split by management / data / control + a graph.
// =============================================================================
#pragma once
#include "core/App.h"
#include "ui/UI.h"
#include "WifiCommon.h"
extern "C" {
  #include "esp_wifi.h"
}

class SnifferApp : public App {
public:
    SnifferApp() { title = "Sniffer"; _self = this; }

    void onEnter() override {
        memset(_graph, 0, sizeof(_graph));
        _mgmt = _data = _ctrl = _total = 0;
        _ch = 1; _hop = true;
        WifiCtl::beginRaw(_ch);
        esp_wifi_set_promiscuous_rx_cb(&rxcb);
        _lastSec = millis();
        markDirty();
    }
    void onExit() override {
        esp_wifi_set_promiscuous_rx_cb(nullptr);
        WifiCtl::stop();
    }

    App* tick(Btn b) override {
        switch (b) {
            case Btn::Back:  return BACK;
            case Btn::Next:  _hop = false; _ch = (_ch % 13) + 1;
                             WifiCtl::setChannel(_ch); markDirty(); return nullptr;
            case Btn::Alt:
            case Btn::Select:_hop = !_hop; markDirty(); return nullptr;
            default: break;
        }
        uint32_t now = millis();
        if (now - _lastSec >= 1000) {
            _lastSec = now;
            _rate = _total - _lastTotal; _lastTotal = _total;
            // shift graph
            memmove(_graph, _graph + 1, sizeof(_graph) - sizeof(_graph[0]));
            _graph[GW-1] = _rate;
            if (_hop) { _ch = (_ch % 13) + 1; WifiCtl::setChannel(_ch); }
            markDirty();
        }
        return nullptr;
    }

    void draw() override {
        const Palette& p = theme();
        char hdr[24]; snprintf(hdr, sizeof(hdr), "Sniffer  ch%d%s",
                               _ch, _hop ? "~" : "");
        UI::header(hdr);
        M5.Display.fillRect(0, UI::bodyTop(), SCREEN_W, UI::bodyHeight(), p.bg);
        M5.Display.setTextDatum(top_left);
        M5.Display.setTextSize(1);
        int y = UI::bodyTop() + 2;
        M5.Display.setTextColor(p.accent, p.bg);
        char l[40]; snprintf(l, sizeof(l), "%lu pkt/s", (unsigned long)_rate);
        M5.Display.drawString(l, 6, y);
        M5.Display.setTextColor(p.text, p.bg);
        snprintf(l, sizeof(l), "M:%lu D:%lu C:%lu",
                 (unsigned long)_mgmt, (unsigned long)_data, (unsigned long)_ctrl);
        M5.Display.drawString(l, 6, y + 13);

        // bar graph of pkt/s history
        int gx = 6, gy = UI::bodyBottom() - 4, gh = 34;
        uint32_t mx = 1; for (int i=0;i<GW;i++) if(_graph[i]>mx) mx=_graph[i];
        for (int i = 0; i < GW; ++i) {
            int bh = (int)((uint64_t)_graph[i] * gh / mx);
            M5.Display.fillRect(gx + i*2, gy - bh, 1, bh, p.accent);
        }
        UI::footer("Ch+", _hop ? "Lock" : "Hop", "Back");
    }

private:
    static constexpr int GW = 100;

    static void rxcb(void* buf, wifi_promiscuous_pkt_type_t type) {
        if (!_self) return;
        _self->_total++;
        switch (type) {
            case WIFI_PKT_MGMT: _self->_mgmt++; break;
            case WIFI_PKT_DATA: _self->_data++; break;
            default:            _self->_ctrl++; break;
        }
    }

    inline static SnifferApp* _self = nullptr;
    volatile uint32_t _total=0, _mgmt=0, _data=0, _ctrl=0;
    uint32_t _lastTotal=0, _rate=0, _lastSec=0;
    uint32_t _graph[GW];
    uint8_t  _ch = 1;
    bool     _hop = true;
};
