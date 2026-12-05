// =============================================================================
//  TVBGoneApp.h  -  Blast a sequence of TV "power" codes from the IR LED.
//     Covers the most common protocols (NEC, Samsung, Sony) which between
//     them switch off the large majority of televisions.
// =============================================================================
#pragma once
#include "core/App.h"
#include "ui/UI.h"
#include <IRremoteESP8266.h>
#include <IRsend.h>

class TVBGoneApp : public App {
public:
    TVBGoneApp() { title = "TV-B-Gone"; }

    void onEnter() override { _ir.begin(); markDirty(); }

    App* tick(Btn b) override {
        if (b == Btn::Back) { _run = false; return BACK; }
        if (b == Btn::Select || b == Btn::Alt) {
            _run = !_run; _idx = 0; _rounds = 0; markDirty();
        }
        if (_run) blastNext();
        return nullptr;
    }

    void draw() override {
        const Palette& p = theme();
        UI::header("TV-B-Gone");
        M5.Display.fillRect(0, UI::bodyTop(), SCREEN_W, UI::bodyHeight(), p.bg);
        M5.Display.setTextDatum(middle_center);
        M5.Display.setFont(&fonts::Font0);
        if (_run) {
            M5.Display.setTextSize(2);
            M5.Display.setTextColor(p.text, p.bg);
            M5.Display.drawString("SENDING", SCREEN_W/2, UI::bodyTop()+20);
            M5.Display.setTextSize(1);
            char s[32];
            snprintf(s, sizeof(s), "code %d / %d", _idx + 1, CODE_COUNT);
            M5.Display.drawString(s, SCREEN_W/2, UI::bodyTop()+48);
            // progress bar
            int bw = 160, bx = (SCREEN_W-bw)/2, by = UI::bodyTop()+62;
            M5.Display.drawRect(bx, by, bw, 8, p.accent);
            M5.Display.fillRect(bx+1, by+1, (bw-2)*(_idx+1)/CODE_COUNT, 6, p.accent);
        } else {
            M5.Display.setTextSize(1);
            M5.Display.setTextColor(p.textDim, p.bg);
            M5.Display.drawString("Point at the TV", SCREEN_W/2, UI::bodyTop()+28);
            M5.Display.setTextColor(p.text, p.bg);
            M5.Display.drawString("Press OK to blast", SCREEN_W/2, UI::bodyTop()+46);
        }
        UI::footer("-", _run ? "Stop" : "Start", "Back");
    }

private:
    enum { P_NEC, P_SAMSUNG, P_SONY12, P_SONY15, P_SONY20 };
    struct Code { uint8_t proto; uint64_t data; uint16_t bits; };

    void blastNext() {
        if (_idx >= CODE_COUNT) {               // finished a full pass
            _idx = 0;
            if (++_rounds >= 2) { _run = false; markDirty(); return; }
        }
        const Code& c = CODES[_idx];
        switch (c.proto) {
            case P_NEC:     _ir.sendNEC(c.data, c.bits); break;
            case P_SAMSUNG: _ir.sendSAMSUNG(c.data, c.bits); break;
            default:        _ir.sendSony(c.data, c.bits, 2); break; // 2 repeats
        }
        if (settings.sound) M5.Speaker.tone(3200, 6);
        _idx++;
        markDirty();
        delay(45);
    }

    IRsend _ir{IR_TX_PIN};
    bool     _run = false;
    int      _idx = 0, _rounds = 0;

    static constexpr Code CODES[] = {
        {P_NEC,     0x20DF10EF, 32},   // LG
        {P_NEC,     0x807F08F7, 32},   // common NEC TV
        {P_NEC,     0x00FF629D, 32},
        {P_NEC,     0x01FE48B7, 32},
        {P_NEC,     0x10EFEB14, 32},
        {P_NEC,     0x57E3E817, 32},
        {P_SAMSUNG, 0xE0E040BF, 32},   // Samsung
        {P_SAMSUNG, 0xE0E019E6, 32},
        {P_SONY12,  0xA90,      12},   // Sony (3 sizes)
        {P_SONY15,  0x750,      15},
        {P_SONY20,  0xA90,      20},
        {P_NEC,     0x2FD48B7,  32},   // Toshiba
        {P_NEC,     0x2A4C28D7, 32},   // Sharp-ish
        {P_NEC,     0x8166817E, 32},   // Panasonic-ish (NEC frame)
    };

public:
    static constexpr int CODE_COUNT = (int)(sizeof(CODES) / sizeof(CODES[0]));
};
