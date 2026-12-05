// =============================================================================
//  IRRemoteApp.h  -  Universal IR remote: pick a brand, send a function.
//     BtnB = next function, BtnA = send, BtnA(hold) = next brand.
// =============================================================================
#pragma once
#include "core/App.h"
#include "ui/UI.h"
#include <IRremoteESP8266.h>
#include <IRsend.h>

class IRRemoteApp : public App {
public:
    IRRemoteApp() { title = "IR Remote"; }

    void onEnter() override { _ir.begin(); markDirty(); }

    App* tick(Btn b) override {
        switch (b) {
            case Btn::Back:   return BACK;
            case Btn::Next:   _fn = (_fn+1) % FUNCS; markDirty(); return nullptr;
            case Btn::Alt:    _brand = (_brand+1) % BRANDS; markDirty(); return nullptr;
            case Btn::Select: send(); markDirty(); return nullptr;
            default: return nullptr;
        }
    }

    void draw() override {
        const Palette& p = theme();
        UI::header("IR Remote");
        M5.Display.fillRect(0, UI::bodyTop(), SCREEN_W, UI::bodyHeight(), p.bg);
        M5.Display.setFont(&fonts::Font0);
        M5.Display.setTextDatum(middle_center);
        M5.Display.setTextColor(p.textDim, p.bg);
        M5.Display.setTextSize(1);
        M5.Display.drawString(BRAND_NAME[_brand], SCREEN_W/2, UI::bodyTop()+12);
        M5.Display.setTextColor(p.text, p.bg);
        M5.Display.setTextSize(2);
        M5.Display.drawString(FUNC_NAME[_fn], SCREEN_W/2, UI::bodyTop()+40);
        M5.Display.setTextSize(1);
        if (_sent) {
            M5.Display.setTextColor(p.good==p.bg?p.text:p.good, p.bg);
            M5.Display.drawString("sent", SCREEN_W/2, UI::bodyTop()+66);
        }
        UI::footer("Fn", "Send", "Brand");
    }

private:
    enum { PWR, VUP, VDN, CUP, CDN, MUTE, FUNCS };
    enum { SAMSUNG, LG, SONY, NEC, BRANDS };

    void send() {
        uint64_t code = CODES[_brand][_fn];
        switch (_brand) {
            case SAMSUNG: _ir.sendSAMSUNG(code, 32); break;
            case SONY:    _ir.sendSony(code, 12, 2); break;
            default:      _ir.sendNEC(code, 32);     break; // LG + NEC
        }
        if (settings.sound) M5.Speaker.tone(3200, 8);
        _sent = true;
    }

    static constexpr const char* FUNC_NAME[FUNCS]  =
        {"Power", "Vol +", "Vol -", "Ch +", "Ch -", "Mute"};
    static constexpr const char* BRAND_NAME[BRANDS] =
        {"Samsung", "LG", "Sony", "NEC/Other"};

    // [brand][function]
    static constexpr uint64_t CODES[BRANDS][FUNCS] = {
        // Samsung
        {0xE0E040BF, 0xE0E0E01F, 0xE0E0D02F, 0xE0E048B7, 0xE0E008F7, 0xE0E0F00F},
        // LG (NEC)
        {0x20DF10EF, 0x20DF40BF, 0x20DFC03F, 0x20DF00FF, 0x20DF807F, 0x20DF906F},
        // Sony (12-bit)
        {0xA90, 0x490, 0xC90, 0x090, 0x890, 0x290},
        // Generic NEC
        {0x807F08F7, 0x807F18E7, 0x807F08F7, 0x807F28D7, 0x807FA857, 0x807F8877},
    };

    IRsend _ir{IR_TX_PIN};
    int  _brand = 0, _fn = 0;
    bool _sent = false;
};
