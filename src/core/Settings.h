// =============================================================================
//  Settings.h  -  Persistent settings backed by NVS (Preferences).
// =============================================================================
#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include "config.h"

class Settings {
public:
    uint8_t  brightness = DEFAULT_BRIGHTNESS;
    uint8_t  theme      = 0;      // 0 flipper, 1 flipperDark, 2 phantom, 3 ice
    bool     sound      = true;   // UI click beeps
    uint32_t xp         = 0;      // "phantom pet" experience
    int16_t  tzMin      = 0;      // timezone offset from UTC, in minutes
    char     wifiSsid[33] = "";   // station creds for NTP / tools
    char     wifiPass[65] = "";

    void begin() {
        _p.begin("phantom", false);
        brightness = _p.getUChar("bri", DEFAULT_BRIGHTNESS);
        theme      = _p.getUChar("theme", 0);
        sound      = _p.getBool("snd", true);
        xp         = _p.getUInt("xp", 0);
        tzMin      = _p.getShort("tz", 0);
        _p.getString("wssid", wifiSsid, sizeof(wifiSsid));
        _p.getString("wpass", wifiPass, sizeof(wifiPass));
    }

    void save() {
        _p.putUChar("bri", brightness);
        _p.putUChar("theme", theme);
        _p.putBool("snd", sound);
        _p.putUInt("xp", xp);
    }

    void saveTz()  { _p.putShort("tz", tzMin); }

    void saveWifi(const char* s, const char* pw) {
        strncpy(wifiSsid, s, sizeof(wifiSsid) - 1); wifiSsid[sizeof(wifiSsid)-1] = 0;
        strncpy(wifiPass, pw, sizeof(wifiPass) - 1); wifiPass[sizeof(wifiPass)-1] = 0;
        _p.putString("wssid", wifiSsid);
        _p.putString("wpass", wifiPass);
    }

    // Pet progression: each level costs a bit more XP.
    int level() const { return 1 + (int)(sqrtf((float)xp) / 4.0f); }
    void addXp(uint32_t n) { xp += n; _p.putUInt("xp", xp); }

private:
    Preferences _p;
};

// Single global instance.
extern Settings settings;
