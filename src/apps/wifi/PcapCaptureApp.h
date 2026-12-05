// =============================================================================
//  PcapCaptureApp.h  -  Raw 802.11 frame capture to a real .pcap file.
//     Packets land in a small RAM ring (promiscuous callbacks must stay fast)
//     and are flushed to flash from tick(). Download /capture.pcap from the
//     Web UI and open it straight in Wireshark, or feed it to hcxpcapngtool
//     for a hashcat 22000 handshake export.
// =============================================================================
#pragma once
#include "core/App.h"
#include "ui/UI.h"
#include "WifiCommon.h"
#include <LittleFS.h>
extern "C" {
  #include "esp_wifi.h"
}

class PcapCaptureApp : public App {
public:
    PcapCaptureApp() { title = "PCAP Capture"; _self = this; }

    void onEnter() override {
        _ch = 1; _hop = true; _run = false; _tHop = millis();
        _head = _tail = 0;
        _bytes = fileSize();
        markDirty();
    }
    void onExit() override { stopCap(); }

    App* tick(Btn b) override {
        switch (b) {
            case Btn::Back: stopCap(); return BACK;
            case Btn::Next: _run ? stopCap() : startCap(); markDirty(); return nullptr;
            case Btn::Alt:
                if (!_run) { LittleFS.remove(PATH); _bytes = 0; markDirty(); }
                return nullptr;
            default: break;
        }
        if (_run) {
            drain();
            uint32_t now = millis();
            if (_hop && now - _tHop >= 300) {
                _tHop = now; _ch = (_ch % 13) + 1; WifiCtl::setChannel(_ch);
            }
            if (_bytes >= CAP_BYTES) stopCap();
            markDirty();
        }
        return nullptr;
    }

    void draw() override {
        const Palette& p = theme();
        UI::header("PCAP Capture");
        M5.Display.fillRect(0, UI::bodyTop(), SCREEN_W, UI::bodyHeight(), p.bg);
        M5.Display.setFont(&fonts::Font0); M5.Display.setTextSize(1);
        M5.Display.setTextDatum(middle_center);
        M5.Display.setTextColor(_run ? (p.warn==p.bg?p.text:p.warn) : p.textDim, p.bg);
        char s1[24]; snprintf(s1, sizeof(s1), _run ? "REC ch%d" : "stopped", _ch);
        M5.Display.setTextSize(2);
        M5.Display.drawString(s1, SCREEN_W/2, UI::bodyTop()+20);
        M5.Display.setTextSize(1);
        M5.Display.setTextColor(p.text, p.bg);
        char s2[32]; snprintf(s2, sizeof(s2), "%lu / %lu KB",
                              (unsigned long)(_bytes/1024), (unsigned long)(CAP_BYTES/1024));
        M5.Display.drawString(s2, SCREEN_W/2, UI::bodyTop()+44);
        M5.Display.setTextColor(p.textDim, p.bg);
        M5.Display.drawString("download in Web UI", SCREEN_W/2, UI::bodyTop()+58);
        UI::footer(_run?"-":"Clear", _run?"Stop":"Start", "Back");
    }

private:
    static constexpr const char* PATH = "/capture.pcap";
    static constexpr uint32_t CAP_BYTES = 400 * 1024UL;   // LittleFS partition is small
    static constexpr int SLOTS  = 24;
    static constexpr int MAXPKT = 300;

    size_t fileSize() {
        File f = LittleFS.open(PATH, FILE_READ);
        if (!f) return 0;
        size_t s = f.size(); f.close(); return s;
    }

    void startCap() {
        _head = _tail = 0;
        _f = LittleFS.open(PATH, FILE_APPEND);
        if (_f && _f.size() == 0) {
            static const uint8_t gh[24] = {
                0xd4,0xc3,0xb2,0xa1,  0x02,0x00, 0x04,0x00,
                0,0,0,0,  0,0,0,0,
                0xff,0xff,0x00,0x00,  105,0,0,0   // snaplen 65535, linktype IEEE802.11
            };
            _f.write(gh, sizeof(gh));
        }
        _bytes = _f ? _f.size() : 0;
        WifiCtl::beginRaw(_ch);
        esp_wifi_set_promiscuous_rx_cb(&cb);
        _run = true;
    }

    void stopCap() {
        if (!_run) return;
        esp_wifi_set_promiscuous_rx_cb(nullptr);
        WifiCtl::stop();
        _run = false;
        drain();
        if (_f) _f.close();
    }

    static void cb(void* buf, wifi_promiscuous_pkt_type_t type) {
        if (!_self || !_self->_run) return;
        int next = (_self->_head + 1) % SLOTS;
        if (next == _self->_tail) return;            // ring full, drop this one
        auto* pkt = (wifi_promiscuous_pkt_t*)buf;
        int n = pkt->rx_ctrl.sig_len;
        if (n <= 0) return;
        int store = (n > MAXPKT) ? MAXPKT : n;
        auto& slot = _self->_ring[_self->_head];
        memcpy(slot.data, pkt->payload, store);
        slot.len  = (uint16_t)store;
        slot.orig = (uint16_t)n;
        _self->_head = next;
    }

    void drain() {
        while (_tail != _head) {
            auto& slot = _ring[_tail];
            if (_f) {
                uint32_t ts_sec  = millis() / 1000;
                uint32_t ts_usec = (millis() % 1000) * 1000;
                uint32_t rh[4] = { ts_sec, ts_usec, (uint32_t)slot.len, (uint32_t)slot.orig };
                _f.write((const uint8_t*)rh, sizeof(rh));
                _f.write(slot.data, slot.len);
                _bytes += sizeof(rh) + slot.len;
            }
            _tail = (_tail + 1) % SLOTS;
        }
    }

    struct Slot { uint16_t len, orig; uint8_t data[MAXPKT]; };
    inline static PcapCaptureApp* _self = nullptr;
    Slot     _ring[SLOTS];
    volatile int _head = 0, _tail = 0;
    File     _f;
    uint8_t  _ch = 1;
    bool     _run = false, _hop = true;
    uint32_t _tHop = 0, _bytes = 0;
};
