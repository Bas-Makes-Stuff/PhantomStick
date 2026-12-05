// =============================================================================
//  Settings.h  -  Persistent settings backed by NVS (Preferences).
// =============================================================================
#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include "config.h"

class Settings {
public:
    uint8_t brightness = DEFAULT_BRIGHTNESS;
    uint8_t theme      = 0;      // 0 = phantom (green), 1 = amber, 2 = ice
    bool    sound      = true;   // UI click beeps

    void begin() {
        _p.begin("phantom", false);
        brightness = _p.getUChar("bri", DEFAULT_BRIGHTNESS);
        theme      = _p.getUChar("theme", 0);
        sound      = _p.getBool("snd", true);
    }

    void save() {
        _p.putUChar("bri", brightness);
        _p.putUChar("theme", theme);
        _p.putBool("snd", sound);
    }

private:
    Preferences _p;
};

// Single global instance.
extern Settings settings;
