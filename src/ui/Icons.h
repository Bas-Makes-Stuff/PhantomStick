// =============================================================================
//  Icons.h  -  Original 11x11 1-bit icons + the "Phantom" mascot.
//              Flipper-style monochrome glyphs drawn pixel by pixel.
// =============================================================================
#pragma once
#include <M5Unified.h>

enum class Ico : uint8_t {
    None, Wifi, Bluetooth, IR, Settings, Info, System, Skull, Radio, Games,
    Light, Clock, Level, Tools, Star, Lock
};

namespace Icons {

// Each icon = 11 rows; within a row, bit (10-col) set means "ink".
static const uint16_t WIFI[11]   = {0,0,0,0,0x006,0x006,0x036,0x036,0x1B6,0x1B6,0x1B6};
static const uint16_t BT[11]     = {0x060,0x050,0x048,0x144,0x0A8,0x070,0x0A8,0x144,0x048,0x050,0x060};
static const uint16_t IRR[11]    = {0x1FC,0x104,0x174,0x104,0x1FC,0x104,0x124,0x104,0x1FC,0,0};
static const uint16_t GEAR[11]   = {0,0x3FE,0x080,0,0x3FE,0x008,0,0x3FE,0x020,0,0};
static const uint16_t INFO[11]   = {0,0x0F8,0x104,0x222,0x202,0x222,0x222,0x222,0x104,0x0F8,0};
static const uint16_t CHIP[11]   = {0x0A8,0x1FC,0x104,0x174,0x154,0x174,0x104,0x1FC,0x0A8,0,0};
static const uint16_t SKULL[11]  = {0x0F8,0x1FC,0x2FA,0x376,0x356,0x3FE,0x174,0x0F8,0x0A8,0x0A8,0};
static const uint16_t TOWER[11]  = {0x020,0x020,0x070,0x0A8,0x124,0x020,0x070,0x070,0x0D8,0x0D8,0};
static const uint16_t PAD[11]    = {0,0x3FE,0x252,0x3FE,0x252,0x3FE,0,0,0,0,0};
static const uint16_t LIGHT[11]  = {0x070,0x088,0x104,0x104,0x104,0x088,0x070,0x070,0x070,0x050,0};
static const uint16_t CLOCK[11]  = {0x0F8,0x104,0x202,0x222,0x232,0x202,0x202,0x104,0x0F8,0,0};
static const uint16_t LEVEL[11]  = {0x020,0x020,0x020,0x3FE,0x020,0x020,0x020,0,0,0,0};
static const uint16_t WRENCH[11] = {0x00C,0x01C,0x018,0x030,0x060,0x0C0,0x180,0x380,0x300,0,0};
static const uint16_t STAR[11]   = {0x010,0x010,0x1FE,0x0FC,0x3FE,0x1C6,0x102,0x102,0,0,0};
static const uint16_t LOCKI[11]  = {0x070,0x088,0x088,0x0F8,0x0F8,0x0F8,0x0F8,0x0F8,0x0F8,0,0};

inline const uint16_t* bits(Ico i) {
    switch (i) {
        case Ico::Wifi:      return WIFI;
        case Ico::Bluetooth: return BT;
        case Ico::IR:        return IRR;
        case Ico::Settings:  return GEAR;
        case Ico::Info:      return INFO;
        case Ico::System:    return CHIP;
        case Ico::Skull:     return SKULL;
        case Ico::Radio:     return TOWER;
        case Ico::Games:     return PAD;
        case Ico::Light:     return LIGHT;
        case Ico::Clock:     return CLOCK;
        case Ico::Level:     return LEVEL;
        case Ico::Tools:     return WRENCH;
        case Ico::Star:      return STAR;
        case Ico::Lock:      return LOCKI;
        default:             return nullptr;
    }
}

inline void draw(int x, int y, Ico i, uint16_t color) {
    const uint16_t* r = bits(i);
    if (!r) return;
    for (int row = 0; row < 11; ++row)
        for (int c = 0; c < 11; ++c)
            if (r[row] & (1 << (10 - c)))
                M5.Display.drawPixel(x + c, y + row, color);
}

// The Phantom mascot: a friendly pixel ghost. baseY = bottom of the sprite.
// `s` scales the whole sprite (1.0 = the original 30x34).
inline void mascot(int cx, int baseY, uint16_t fg, uint16_t bg, bool blink,
                   float s = 1.0f) {
    auto S = [s](int v){ return (int)(v * s + 0.5f); };
    int w = S(30), h = S(34);
    int left = cx - w / 2, top = baseY - h;
    M5.Display.fillRoundRect(left, top, w, h, S(12), fg);
    // scalloped bottom (carve with background)
    for (int i = 0; i < 3; ++i)
        M5.Display.fillCircle(left + S(6) + i * S(9), baseY - 1, S(4), bg);
    M5.Display.fillRect(left, baseY, w, S(4), bg);
    // eyes
    int ey = top + S(15);
    M5.Display.fillCircle(cx - S(6), ey, S(4), bg);
    M5.Display.fillCircle(cx + S(6), ey, S(4), bg);
    if (!blink) {
        M5.Display.fillCircle(cx - S(5), ey + S(1), S(2), fg);
        M5.Display.fillCircle(cx + S(7), ey + S(1), S(2), fg);
    } else {
        M5.Display.drawFastHLine(cx - S(9), ey, S(7), fg);
        M5.Display.drawFastHLine(cx + S(3), ey, S(7), fg);
    }
    // little mouth
    M5.Display.fillCircle(cx, ey + S(9), S(2), bg);
}

} // namespace Icons
