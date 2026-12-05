// =============================================================================
//  ClockApp.h  -  Show the RTC time/date; quick-set hour & minute.
//     BtnB selects field, BtnA = +1, BtnA(hold) = -1.
// =============================================================================
#pragma once
#include "core/App.h"
#include "ui/UI.h"

class ClockApp : public App {
public:
    ClockApp() { title = "Clock"; }

    App* tick(Btn b) override {
        switch (b) {
            case Btn::Back:   return BACK;
            case Btn::Next:   _field ^= 1; markDirty(); return nullptr;
            case Btn::Select: adjust(+1); markDirty(); return nullptr;
            case Btn::Alt:    adjust(-1); markDirty(); return nullptr;
            default: break;
        }
        if (millis() - _t > 500) { _t = millis(); markDirty(); }
        return nullptr;
    }

    void draw() override {
        const Palette& p = theme();
        UI::header("Clock");
        M5.Display.fillRect(0, UI::bodyTop(), SCREEN_W, UI::bodyHeight(), p.bg);

        auto dt = M5.Rtc.getDateTime();
        char hhmm[6]; snprintf(hhmm, sizeof(hhmm), "%02d:%02d",
                               dt.time.hours, dt.time.minutes);

        M5.Display.setFont(&fonts::Font0);
        M5.Display.setTextDatum(middle_center);
        M5.Display.setTextColor(p.text, p.bg);
        M5.Display.setTextSize(4);
        M5.Display.drawString(hhmm, SCREEN_W/2, UI::bodyTop() + 36);

        M5.Display.setTextSize(1);
        char sec[8]; snprintf(sec, sizeof(sec), ":%02d", dt.time.seconds);
        M5.Display.setTextColor(p.textDim, p.bg);
        M5.Display.drawString(sec, SCREEN_W/2 + 92, UI::bodyTop() + 44);

        char date[16];
        snprintf(date, sizeof(date), "%04d-%02d-%02d",
                 dt.date.year, dt.date.month, dt.date.date);
        M5.Display.setTextColor(p.text, p.bg);
        M5.Display.drawString(date, SCREEN_W/2, UI::bodyTop() + 68);

        // which field is being edited
        M5.Display.setTextColor(p.accent == p.bg ? p.text : p.accent, p.bg);
        M5.Display.setTextDatum(bottom_center);
        M5.Display.drawString(_field == 0 ? "[ hour ]" : "[ minute ]",
                              SCREEN_W/2, UI::bodyBottom());

        UI::footer("Field", "+1", "Back");
    }

private:
    void adjust(int d) {
        auto dt = M5.Rtc.getDateTime();
        if (_field == 0) dt.time.hours   = (dt.time.hours   + 24 + d) % 24;
        else             dt.time.minutes = (dt.time.minutes + 60 + d) % 60;
        dt.time.seconds = 0;
        M5.Rtc.setDateTime(dt);
    }

    uint32_t _t = 0;
    int _field = 0;
};
