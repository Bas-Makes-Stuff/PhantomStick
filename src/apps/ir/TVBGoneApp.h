// =============================================================================
//  TVBGoneApp.h  -  Blast a sequence of TV "power" codes from the IR LED.
//     Large multi-protocol database (NEC, Samsung, Sony, Panasonic, RC5/RC6,
//     JVC) covering the vast majority of televisions worldwide.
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
    enum { P_NEC, P_SAMSUNG, P_SONY, P_PANA, P_RC5, P_RC6, P_JVC };
    struct Code { uint8_t proto; uint64_t data; uint16_t bits; };

    void blastNext() {
        if (_idx >= CODE_COUNT) {               // finished a full pass
            _idx = 0;
            if (++_rounds >= 2) { _run = false; markDirty(); return; }
        }
        const Code& c = CODES[_idx];
        switch (c.proto) {
            case P_NEC:     _ir.sendNEC(c.data, c.bits);         break;
            case P_SAMSUNG: _ir.sendSAMSUNG(c.data, c.bits);     break;
            case P_SONY:    _ir.sendSony(c.data, c.bits, 2);     break; // 2 reps
            case P_PANA:    _ir.sendPanasonic64(c.data, c.bits); break;
            case P_RC5:     _ir.sendRC5(c.data, c.bits);         break;
            case P_RC6:     _ir.sendRC6(c.data, c.bits);         break;
            case P_JVC:     _ir.sendJVC(c.data, c.bits);         break;
        }
        if (settings.sound) M5.Speaker.tone(3200, 6);
        _idx++;
        markDirty();
        delay(40);
    }

    IRsend _ir{IR_TX_PIN};
    bool     _run = false;
    int      _idx = 0, _rounds = 0;

    // Curated worldwide TV power-code database across the common protocols.
    static constexpr Code CODES[] = {
        // --- NEC family (LG, Toshiba, Sharp, Vizio, Insignia, generics) ------
        {P_NEC, 0x20DF10EF, 32},  // LG
        {P_NEC, 0x20DF23DC, 32},  // LG alt
        {P_NEC, 0x807F08F7, 32},  // common NEC TV
        {P_NEC, 0x807F02FD, 32},
        {P_NEC, 0x00FF629D, 32},
        {P_NEC, 0x01FE48B7, 32},
        {P_NEC, 0x10EFEB14, 32},
        {P_NEC, 0x57E3E817, 32},
        {P_NEC, 0x2FD48B7,  32},  // Toshiba
        {P_NEC, 0x02FD48B7, 32},
        {P_NEC, 0x2A4C28D7, 32},  // Sharp
        {P_NEC, 0x40BF12ED, 32},  // Sharp alt
        {P_NEC, 0x8166817E, 32},  // Panasonic (NEC frame)
        {P_NEC, 0x4FB40BF,  32},  // RCA
        {P_NEC, 0x1CE348B7, 32},  // Hisense
        {P_NEC, 0xC73348B7, 32},  // Hisense alt
        {P_NEC, 0x97483BC7, 32},  // TCL / Roku
        {P_NEC, 0x7E8154AB, 32},  // Vizio
        {P_NEC, 0x20DFC03F, 32},  // Philips (NEC frame)
        {P_NEC, 0x20DF40BF, 32},
        {P_NEC, 0xE13C8B7,  32},  // Element / Westinghouse
        {P_NEC, 0x9FF60FA,  32},
        {P_NEC, 0x807FE817, 32},
        // --- Samsung ----------------------------------------------------------
        {P_SAMSUNG, 0xE0E040BF, 32},
        {P_SAMSUNG, 0xE0E019E6, 32},
        {P_SAMSUNG, 0xE0E09966, 32},
        // --- Sony (12 / 15 / 20 bit) -----------------------------------------
        {P_SONY, 0xA90, 12},
        {P_SONY, 0xA90, 15},
        {P_SONY, 0x750, 15},
        {P_SONY, 0xA8B47, 20},
        {P_SONY, 0xA90,  20},
        // --- Panasonic (48-bit) ----------------------------------------------
        {P_PANA, 0x40040100BCBD, 48},
        {P_PANA, 0x400401000405, 48},
        // --- Philips RC5 / RC6 ------------------------------------------------
        {P_RC5, 0x0C,   13},
        {P_RC5, 0x100C, 13},
        {P_RC6, 0x0C,   20},
        {P_RC6, 0x0,    20},
        // --- JVC --------------------------------------------------------------
        {P_JVC, 0xC5E8, 16},
        {P_JVC, 0x3EC0, 16},
    };

public:
    static constexpr int CODE_COUNT = (int)(sizeof(CODES) / sizeof(CODES[0]));
};
