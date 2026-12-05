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
    uint16_t dimSec     = 60;     // auto-dim idle timeout, 0 = off
    bool     pinEnabled = false;  // require PIN at boot
    char     pin[5]     = "";     // 4-digit PIN, not exported via Web UI
    char     favorites[128] = ""; // "|id1|id2|..." quick-launch list

    void begin() {
        _p.begin("phantom", false);
        brightness = _p.getUChar("bri", DEFAULT_BRIGHTNESS);
        theme      = _p.getUChar("theme", 0);
        sound      = _p.getBool("snd", true);
        xp         = _p.getUInt("xp", 0);
        tzMin      = _p.getShort("tz", 0);
        dimSec     = _p.getUShort("dim", 60);
        pinEnabled = _p.getBool("pinOn", false);
        _p.getString("wssid", wifiSsid, sizeof(wifiSsid));
        _p.getString("wpass", wifiPass, sizeof(wifiPass));
        _p.getString("pin",   pin,      sizeof(pin));
        _p.getString("favs",  favorites, sizeof(favorites));
    }

    void save() {
        _p.putUChar("bri", brightness);
        _p.putUChar("theme", theme);
        _p.putBool("snd", sound);
        _p.putUInt("xp", xp);
        _p.putUShort("dim", dimSec);
    }

    void saveTz()  { _p.putShort("tz", tzMin); }

    void saveWifi(const char* s, const char* pw) {
        strncpy(wifiSsid, s, sizeof(wifiSsid) - 1); wifiSsid[sizeof(wifiSsid)-1] = 0;
        strncpy(wifiPass, pw, sizeof(wifiPass) - 1); wifiPass[sizeof(wifiPass)-1] = 0;
        _p.putString("wssid", wifiSsid);
        _p.putString("wpass", wifiPass);
    }

    // Enables the lock and stores a new 4-digit code.
    void setPin(const char* p4) {
        strncpy(pin, p4, 4); pin[4] = 0;
        pinEnabled = true;
        _p.putBool("pinOn", true);
        _p.putString("pin", pin);
    }
    void disablePin() { pinEnabled = false; _p.putBool("pinOn", false); }

    // Pet progression: each level costs a bit more XP.
    int level() const { return 1 + (int)(sqrtf((float)xp) / 4.0f); }
    void addXp(uint32_t n) { xp += n; _p.putUInt("xp", xp); }

    // --- Favorites: "|id1|id2|..." so substring search never partial-matches ---
    bool isFavorite(const char* id) const {
        String f = favorites;
        if (!f.length()) return false;
        String key = String("|") + id + "|";
        return f.indexOf(key) >= 0;
    }
    void toggleFavorite(const char* id) {
        String f = favorites;
        if (!f.length() || f[0] != '|') f = "|" + f;
        String key = String("|") + id + "|";
        int idx = f.indexOf(key);
        if (idx >= 0) f.remove(idx, key.length() - 1);   // keep shared trailing '|'
        else          f += String(id) + "|";
        strncpy(favorites, f.c_str(), sizeof(favorites) - 1);
        favorites[sizeof(favorites) - 1] = 0;
        _p.putString("favs", favorites);
    }
    void importFavorites(const char* raw) {
        strncpy(favorites, raw, sizeof(favorites) - 1);
        favorites[sizeof(favorites) - 1] = 0;
        _p.putString("favs", favorites);
    }

private:
    Preferences _p;
};

// Single global instance.
extern Settings settings;
