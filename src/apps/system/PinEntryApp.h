// =============================================================================
//  PinEntryApp.h  -  4-digit PIN entry, shared by the boot lock screen and the
//     "set a new PIN" flow from Settings.
//     BtnB = change digit (0-9), BtnA(hold) = move cursor, BtnA = confirm.
// =============================================================================
#pragma once
#include "core/App.h"
#include "ui/UI.h"
#include "core/Settings.h"
#include <functional>

class PinEntryApp : public App {
public:
    enum Mode { VERIFY, SET_NEW };
    using OnUnlock = std::function<App*()>;

    // VERIFY: compares entry against settings.pin; correct -> onUnlock() (pushed).
    // SET_NEW: asks for a new code twice; on match, saves + enables, then pops.
    explicit PinEntryApp(Mode m, OnUnlock onUnlock = nullptr)
        : _mode(m), _onUnlock(onUnlock) { title = (m == VERIFY) ? "Locked" : "Set PIN"; }

    void onEnter() override { resetDigits(); _confirming = false; _msg[0] = 0; }

    App* tick(Btn b) override {
        switch (b) {
            case Btn::Back:
                return (_mode == SET_NEW) ? BACK : nullptr;   // locked: no escape
            case Btn::Next:
                _digit[_cur] = (_digit[_cur] + 1) % 10;
                _msg[0] = 0; markDirty(); return nullptr;
            case Btn::Alt:
                _cur = (_cur + 1) % 4;
                _msg[0] = 0; markDirty(); return nullptr;
            case Btn::Select:
                return submit();
            default: return nullptr;
        }
    }

    void draw() override {
        const Palette& p = theme();
        UI::clear();
        UI::header(title);
        M5.Display.setFont(&fonts::Font0);
        M5.Display.setTextDatum(middle_center);

        M5.Display.setTextSize(1);
        M5.Display.setTextColor(p.textDim, p.bg);
        const char* hint = (_mode == VERIFY) ? "enter your PIN"
                          : (_confirming ? "confirm the code" : "set a 4-digit code");
        M5.Display.drawString(hint, SCREEN_W/2, UI::bodyTop()+10);

        M5.Display.setTextSize(3);
        for (int i = 0; i < 4; ++i) {
            char d[2] = { (char)('0' + _digit[i]), 0 };
            int x = SCREEN_W/2 + (i - 2) * 26 + 13;
            bool cur = (i == _cur);
            uint16_t c = cur ? (p.accent == p.bg ? p.text : p.accent) : p.text;
            M5.Display.setTextColor(c, p.bg);
            M5.Display.drawString(d, x, UI::bodyTop()+42);
            if (cur) M5.Display.drawFastHLine(x-8, UI::bodyTop()+62, 16, c);
        }

        if (_msg[0]) {
            M5.Display.setTextSize(1);
            M5.Display.setTextColor(p.warn == p.bg ? p.text : p.warn, p.bg);
            M5.Display.drawString(_msg, SCREEN_W/2, UI::bodyTop()+78);
        }
        UI::footer("Digit", "OK", _mode == SET_NEW ? "Cancel" : "-");
    }

private:
    void resetDigits() { _digit[0]=_digit[1]=_digit[2]=_digit[3]=0; _cur = 0; }

    App* submit() {
        char code[5];
        for (int i = 0; i < 4; ++i) code[i] = (char)('0' + _digit[i]);
        code[4] = 0;

        if (_mode == VERIFY) {
            if (strcmp(code, settings.pin) == 0) {
                if (settings.sound) M5.Speaker.tone(2600, 60);
                return _onUnlock ? _onUnlock() : BACK;
            }
            strcpy(_msg, "wrong code"); resetDigits(); markDirty();
            if (settings.sound) M5.Speaker.tone(200, 120);
            return nullptr;
        }
        // SET_NEW
        if (!_confirming) {
            strcpy(_first, code);
            _confirming = true; resetDigits(); markDirty();
            return nullptr;
        }
        if (strcmp(code, _first) == 0) {
            settings.setPin(code);
            if (settings.sound) M5.Speaker.tone(2600, 80);
            return BACK;
        }
        _confirming = false;
        strcpy(_msg, "no match, retry"); resetDigits(); markDirty();
        if (settings.sound) M5.Speaker.tone(200, 120);
        return nullptr;
    }

    Mode     _mode;
    OnUnlock _onUnlock;
    int      _digit[4] = {0,0,0,0};
    int      _cur = 0;
    bool     _confirming = false;
    char     _first[5] = "";
    char     _msg[16]   = "";
};
