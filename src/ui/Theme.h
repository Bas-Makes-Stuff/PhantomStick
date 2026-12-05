// =============================================================================
//  Theme.h  -  Color palettes (RGB565). Flipper-style monochrome by default.
// =============================================================================
#pragma once
#include <Arduino.h>
#include "core/Settings.h"

struct Palette {
    uint16_t bg;        // background
    uint16_t panel;     // status / footer bar fill
    uint16_t accent;    // selection fill / separators
    uint16_t accentDim; // dim accent
    uint16_t text;      // normal text / icons
    uint16_t textDim;   // secondary text
    uint16_t good;      // ok
    uint16_t warn;      // attack active
};

namespace ThemeDB {
    // Flipper (authentic orange backlight: black ink on orange)
    static const Palette flipper = {
        0xFC00, 0xFC00, 0x0000, 0x0000, 0x0000, 0x79C0, 0x0000, 0x0000
    };
    // Flipper Dark (orange ink on black)
    static const Palette flipperDark = {
        0x0000, 0x0000, 0xFC00, 0x3160, 0xFC00, 0x79C0, 0x07E0, 0xF800
    };
    // Phantom (green terminal)
    static const Palette phantom = {
        0x0000, 0x10A2, 0x07E0, 0x0400, 0xFFFF, 0x8410, 0x07FF, 0xFD20
    };
    // Ice (cyan/blue)
    static const Palette ice = {
        0x0000, 0x10A2, 0x05FF, 0x0219, 0xFFFF, 0x8410, 0x07E0, 0xFD20
    };
}

static constexpr int THEME_COUNT = 4;
static const char* const THEME_NAMES[THEME_COUNT] =
    {"Flipper", "FlipDark", "Phantom", "Ice"};

inline const Palette& theme() {
    switch (settings.theme) {
        case 1:  return ThemeDB::flipperDark;
        case 2:  return ThemeDB::phantom;
        case 3:  return ThemeDB::ice;
        default: return ThemeDB::flipper;
    }
}
