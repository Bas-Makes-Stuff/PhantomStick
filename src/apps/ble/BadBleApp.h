// =============================================================================
//  BadBleApp.h  -  BLE HID keyboard that runs Rubber-Ducky-style payloads.
//     Pair "Phantom KB" from the target's Bluetooth settings, then fire a
//     payload. (Authorised testing on your own devices only.)
// =============================================================================
#pragma once
#include "core/App.h"
#include "ui/UI.h"
#include <NimBLEDevice.h>
#include <NimBLEHIDDevice.h>

class BadBleApp : public App, public NimBLEServerCallbacks {
public:
    BadBleApp() { title = "BadBLE"; }

    void onEnter() override { startHid(); }
    void onExit()  override { NimBLEDevice::deinit(true); }

    // --- connection state ---
    void onConnect(NimBLEServer*) override    { _conn = true;  markDirty(); }
    void onDisconnect(NimBLEServer*) override { _conn = false; markDirty();
                                                NimBLEDevice::startAdvertising(); }

    App* tick(Btn b) override {
        switch (b) {
            case Btn::Back:   return BACK;
            case Btn::Next:   _sel = (_sel+1) % PAYLOADS; markDirty(); return nullptr;
            case Btn::Alt:
            case Btn::Select: if (_conn) runPayload(_sel); return nullptr;
            default: return nullptr;
        }
    }

    void draw() override {
        const Palette& p = theme();
        UI::header("BadBLE");
        M5.Display.fillRect(0, UI::bodyTop(), SCREEN_W, UI::bodyHeight(), p.bg);
        M5.Display.setFont(&fonts::Font0); M5.Display.setTextSize(1);
        M5.Display.setTextDatum(top_left);
        M5.Display.setTextColor(_conn ? (p.good==p.bg?p.text:p.good) : p.textDim, p.bg);
        M5.Display.drawString(_conn ? "PAIRED - ready" : "Pair 'Phantom KB'...",
                              6, UI::bodyTop()+3);
        // payload picker
        M5.Display.setTextColor(p.textDim, p.bg);
        M5.Display.drawString("Payload:", 6, UI::bodyTop()+22);
        M5.Display.setTextColor(p.text, p.bg);
        M5.Display.setTextSize(2);
        M5.Display.setTextDatum(middle_center);
        M5.Display.drawString(PAYLOAD_NAME[_sel], SCREEN_W/2, UI::bodyTop()+48);
        if (_fired) {
            M5.Display.setTextSize(1);
            M5.Display.setTextColor(p.good==p.bg?p.text:p.good, p.bg);
            M5.Display.drawString("sent!", SCREEN_W/2, UI::bodyTop()+70);
        }
        UI::footer("Next", _conn ? "FIRE" : "wait", "Back");
    }

private:
    static constexpr int PAYLOADS = 4;
    static constexpr const char* PAYLOAD_NAME[PAYLOADS] =
        {"Hello msg", "Open URL", "Lock PC", "Rickroll"};

    void startHid() {
        NimBLEDevice::init("Phantom KB");
        NimBLEServer* s = NimBLEDevice::createServer();
        s->setCallbacks(this, false);
        _hid = new NimBLEHIDDevice(s);
        _in  = _hid->inputReport(1);
        _hid->manufacturer()->setValue(std::string("Phantom"));
        _hid->pnp(0x02, 0x05ac, 0x820a, 0x0210);
        _hid->hidInfo(0x00, 0x01);
        _hid->reportMap((uint8_t*)REPORT_MAP, sizeof(REPORT_MAP));
        _hid->startServices();
        _hid->setBatteryLevel(100);

        NimBLEAdvertising* adv = NimBLEDevice::getAdvertising();
        adv->setAppearance(0x03C1);                 // HID keyboard
        adv->addServiceUUID(_hid->hidService()->getUUID());
        adv->start();
    }

    // ---- HID key sending ---------------------------------------------------
    void sendReport(uint8_t mod, uint8_t key) {
        uint8_t r[8] = {mod,0,key,0,0,0,0,0};
        _in->setValue(r, 8); _in->notify();
        delay(7);
        uint8_t z[8] = {0,0,0,0,0,0,0,0};
        _in->setValue(z, 8); _in->notify();
        delay(7);
    }

    // ASCII -> (modifier, usage). Returns false if unmapped.
    static bool ascii(char c, uint8_t& mod, uint8_t& key) {
        mod = 0;
        if (c >= 'a' && c <= 'z') { key = 0x04 + (c-'a'); return true; }
        if (c >= 'A' && c <= 'Z') { key = 0x04 + (c-'A'); mod = 0x02; return true; }
        if (c >= '1' && c <= '9') { key = 0x1E + (c-'1'); return true; }
        switch (c) {
            case '0': key=0x27; return true;
            case ' ': key=0x2C; return true;
            case '\n':key=0x28; return true;
            case '.': key=0x37; return true;
            case ',': key=0x36; return true;
            case '-': key=0x2D; return true;
            case '_': key=0x2D; mod=0x02; return true;
            case '/': key=0x38; return true;
            case ':': key=0x33; mod=0x02; return true;
            case ';': key=0x33; return true;
            case '!': key=0x1E; mod=0x02; return true;
            case '?': key=0x38; mod=0x02; return true;
            case '=': key=0x2E; return true;
            case '@': key=0x1F; mod=0x02; return true;
        }
        return false;
    }

    void type(const char* s) {
        for (const char* p = s; *p; ++p) {
            uint8_t m, k;
            if (ascii(*p, m, k)) sendReport(m, k);
        }
    }

    void runPayload(int idx) {
        _fired = true; markDirty();
        switch (idx) {
            case 0:
                type("Hello from PhantomStick!\n");
                break;
            case 1: // Windows Run -> open URL
                sendReport(0x08, 0x15);           // GUI + r
                delay(400);
                type("https://example.com\n");
                break;
            case 2: // lock workstation
                sendReport(0x08, 0x0F);           // GUI + l
                break;
            case 3: // Run -> rickroll
                sendReport(0x08, 0x15);
                delay(400);
                type("https://youtu.be/dQw4w9WgXcQ\n");
                break;
        }
    }

    // Standard boot-keyboard report map (report id 1, 8-byte input report).
    static constexpr uint8_t REPORT_MAP[] = {
        0x05,0x01, 0x09,0x06, 0xA1,0x01, 0x85,0x01,
        0x05,0x07, 0x19,0xE0, 0x29,0xE7, 0x15,0x00, 0x25,0x01,
        0x75,0x01, 0x95,0x08, 0x81,0x02,
        0x95,0x01, 0x75,0x08, 0x81,0x03,
        0x95,0x06, 0x75,0x08, 0x15,0x00, 0x25,0x65,
        0x05,0x07, 0x19,0x00, 0x29,0x65, 0x81,0x00,
        0xC0
    };

    NimBLEHIDDevice*     _hid = nullptr;
    NimBLECharacteristic* _in = nullptr;
    bool _conn = false, _fired = false;
    int  _sel = 0;
};
