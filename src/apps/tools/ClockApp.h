// =============================================================================
//  ClockApp.h  -  Show the RTC time/date; quick-set, timezone, and NTP sync.
//     BtnB cycles field (hour / minute / tz / NTP), BtnA = +1 / action,
//     BtnA(hold) = -1. NTP uses the WiFi creds saved via the Web UI.
// =============================================================================
#pragma once
#include "core/App.h"
#include "ui/UI.h"
#include <WiFi.h>
#include <time.h>

class ClockApp : public App {
public:
    ClockApp() { title = "Clock"; }

    App* tick(Btn b) override {
        switch (b) {
            case Btn::Back:   return BACK;
            case Btn::Next:   _field = (_field + 1) % 4; markDirty(); return nullptr;
            case Btn::Select: action(+1); markDirty(); return nullptr;
            case Btn::Alt:    action(-1); markDirty(); return nullptr;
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
        M5.Display.drawString(hhmm, SCREEN_W/2, UI::bodyTop() + 30);

        M5.Display.setTextSize(1);
        char sec[8]; snprintf(sec, sizeof(sec), ":%02d", dt.time.seconds);
        M5.Display.setTextColor(p.textDim, p.bg);
        M5.Display.drawString(sec, SCREEN_W/2 + 92, UI::bodyTop() + 38);

        char date[16];
        snprintf(date, sizeof(date), "%04d-%02d-%02d",
                 dt.date.year, dt.date.month, dt.date.date);
        M5.Display.setTextColor(p.text, p.bg);
        M5.Display.drawString(date, SCREEN_W/2, UI::bodyTop() + 58);

        // field selector / status line
        M5.Display.setTextColor(p.accent == p.bg ? p.text : p.accent, p.bg);
        char fl[24];
        float tz = settings.tzMin / 60.0f;
        switch (_field) {
            case 0: snprintf(fl, sizeof(fl), "[ hour ]"); break;
            case 1: snprintf(fl, sizeof(fl), "[ minute ]"); break;
            case 2: snprintf(fl, sizeof(fl), "[ UTC%+.1f ]", tz); break;
            default: snprintf(fl, sizeof(fl), _msg[0] ? "[ %s ]" : "[ NTP: OK=sync ]",
                              _msg); break;
        }
        M5.Display.drawString(fl, SCREEN_W/2, UI::bodyTop() + 74);

        UI::footer("Field", _field == 3 ? "Sync" : "+1", "Back");
    }

private:
    void action(int d) {
        if (_field == 3) { if (d > 0) syncNtp(); return; }
        auto dt = M5.Rtc.getDateTime();
        if (_field == 0)      dt.time.hours   = (dt.time.hours   + 24 + d) % 24;
        else if (_field == 1) dt.time.minutes = (dt.time.minutes + 60 + d) % 60;
        else {   // timezone in 30-min steps, clamped to +/-14h
            settings.tzMin += d * 30;
            if (settings.tzMin >  840) settings.tzMin =  840;
            if (settings.tzMin < -840) settings.tzMin = -840;
            settings.saveTz();
            return;
        }
        dt.time.seconds = 0;
        M5.Rtc.setDateTime(dt);
    }

    void syncNtp() {
        if (!settings.wifiSsid[0]) { strcpy(_msg, "set WiFi!"); return; }
        UI::banner("NTP", "connecting...", settings.wifiSsid, theme().accent);

        WiFi.mode(WIFI_STA);
        WiFi.begin(settings.wifiSsid, settings.wifiPass);
        uint32_t t0 = millis();
        while (WiFi.status() != WL_CONNECTED && millis() - t0 < 9000) delay(120);

        if (WiFi.status() != WL_CONNECTED) {
            strcpy(_msg, "wifi fail");
            WiFi.disconnect(true); WiFi.mode(WIFI_OFF); return;
        }
        UI::banner("NTP", "getting time...", nullptr, theme().accent);
        configTime(settings.tzMin * 60, 0, "pool.ntp.org", "time.nist.gov");
        struct tm ti;
        if (getLocalTime(&ti, 9000)) {
            m5::rtc_datetime_t dt;
            dt.date.year    = ti.tm_year + 1900;
            dt.date.month   = ti.tm_mon + 1;
            dt.date.date    = ti.tm_mday;
            dt.time.hours   = ti.tm_hour;
            dt.time.minutes = ti.tm_min;
            dt.time.seconds = ti.tm_sec;
            M5.Rtc.setDateTime(dt);
            strcpy(_msg, "synced!");
            if (settings.sound) { M5.Speaker.tone(2600, 70); }
        } else {
            strcpy(_msg, "ntp fail");
        }
        WiFi.disconnect(true); WiFi.mode(WIFI_OFF);
    }

    uint32_t _t = 0;
    int  _field = 0;
    char _msg[12] = "";
};
