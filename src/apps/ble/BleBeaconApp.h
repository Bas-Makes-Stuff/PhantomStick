// =============================================================================
//  BleBeaconApp.h  -  Broadcast a steady iBeacon / Eddystone beacon.
//     Unlike BLE Spam (which floods changing adverts), this emits one stable
//     beacon so phones/apps see a consistent "known" beacon nearby.
//     Modes: Apple iBeacon, Eddystone-URL, Eddystone-UID.
// =============================================================================
#pragma once
#include "core/App.h"
#include "ui/UI.h"
#include <NimBLEDevice.h>

class BleBeaconApp : public App {
public:
    BleBeaconApp() { title = "BLE Beacon"; }

    void onExit() override { if (_run) stop(); }

    App* tick(Btn b) override {
        switch (b) {
            case Btn::Back:   if (_run) stop(); return BACK;
            case Btn::Next:
                _mode = (_mode + 1) % MODES;
                if (_run) apply();              // live-swap the beacon
                markDirty();
                return nullptr;
            case Btn::Alt:
            case Btn::Select: _run ? stop() : start(); markDirty(); return nullptr;
            default: break;
        }
        return nullptr;
    }

    void draw() override {
        const Palette& p = theme();
        UI::header("BLE Beacon");
        M5.Display.fillRect(0, UI::bodyTop(), SCREEN_W, UI::bodyHeight(), p.bg);
        M5.Display.setFont(&fonts::Font0);
        M5.Display.setTextDatum(middle_center);
        M5.Display.setTextColor(p.textDim, p.bg);
        M5.Display.setTextSize(1);
        M5.Display.drawString("Type:", SCREEN_W/2, UI::bodyTop()+10);
        M5.Display.setTextColor(p.text, p.bg);
        M5.Display.setTextSize(2);
        M5.Display.drawString(MODE_NAME[_mode], SCREEN_W/2, UI::bodyTop()+30);
        M5.Display.setTextSize(1);
        M5.Display.setTextColor(_run ? (p.good==p.bg?p.text:p.good) : p.textDim, p.bg);
        M5.Display.drawString(_run ? ">> broadcasting" : "idle",
                              SCREEN_W/2, UI::bodyTop()+56);
        UI::footer("Type", _run ? "Stop" : "Start", "Back");
    }

private:
    static constexpr int MODES = 3;
    static constexpr const char* MODE_NAME[MODES] =
        {"iBeacon", "Eddy URL", "Eddy UID"};

    void start() {
        NimBLEDevice::init("PhantomStick");
        NimBLEDevice::setPower(ESP_PWR_LVL_P9);
        _adv = NimBLEDevice::getAdvertising();
        _run = true;
        apply();
    }

    void stop() {
        if (_adv) _adv->stop();
        NimBLEDevice::deinit(true);
        _adv = nullptr; _run = false;
    }

    void apply() {
        if (!_adv) return;
        _adv->stop();
        NimBLEAdvertisementData ad;
        ad.setFlags(0x06);
        switch (_mode) {
            case 0: ad.setManufacturerData(iBeacon());                     break;
            case 1: ad.setServiceData(NimBLEUUID((uint16_t)0xFEAA), eddyURL()); break;
            case 2: ad.setServiceData(NimBLEUUID((uint16_t)0xFEAA), eddyUID()); break;
        }
        _adv->setAdvertisementData(ad);
        _adv->start();
    }

    // Apple iBeacon: 4C 00 | 02 15 | 16-byte UUID | major | minor | tx power
    std::string iBeacon() {
        static const uint8_t uuid[16] = {
            0x50,0x68,0x61,0x6E,0x74,0x6F,0x6D,0x53,
            0x74,0x69,0x63,0x6B,0x00,0x00,0x00,0x01};
        std::string d(25, '\0');
        d[0]=0x4C; d[1]=0x00; d[2]=0x02; d[3]=0x15;
        for (int i = 0; i < 16; ++i) d[4+i] = (char)uuid[i];
        d[20]=0x00; d[21]=0x01;        // major
        d[22]=0x00; d[23]=0x02;        // minor
        d[24]=(char)0xC5;              // measured power (-59 dBm)
        return d;
    }

    // Eddystone-URL frame: 10 | txpwr | scheme | url...
    std::string eddyURL() {
        std::string d;
        d += (char)0x10;               // URL frame type
        d += (char)0xEB;               // ranging data (tx power)
        d += (char)0x03;               // scheme 0x03 = "https://"
        d += "m5stack";
        d += (char)0x07;               // ".com"
        return d;
    }

    // Eddystone-UID frame: 00 | txpwr | 10-byte namespace | 6-byte instance | 00 00
    std::string eddyUID() {
        std::string d(20, '\0');
        d[0]=0x00; d[1]=(char)0xEB;
        const char* ns = "PHANTOM-ID";   // 10-byte namespace
        for (int i = 0; i < 10; ++i) d[2+i] = ns[i];
        d[12]=0x00; d[13]=0x00; d[14]=0x00;
        d[15]=0x00; d[16]=0x00; d[17]=0x01;  // instance
        return d;
    }

    NimBLEAdvertising* _adv = nullptr;
    int  _mode = 0;
    bool _run  = false;
};
