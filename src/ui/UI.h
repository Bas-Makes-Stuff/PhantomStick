// =============================================================================
//  UI.h  -  Flipper-style drawing helpers.
//           Status bar, inverted-selection list with icons, footer, dialogs.
// =============================================================================
#pragma once
#include <M5Unified.h>
#include "Theme.h"
#include "Icons.h"
#include "config.h"

namespace UI {

static constexpr int HEADER_H = 16;
static constexpr int FOOTER_H = 14;
static constexpr int ROW_H    = 15;
static constexpr int LIST_TOP = HEADER_H + 1;

inline void clear() { M5.Display.fillScreen(theme().bg); }

inline int bodyTop()    { return LIST_TOP; }
inline int bodyBottom() { return SCREEN_H - FOOTER_H - 1; }
inline int bodyHeight() { return bodyBottom() - bodyTop(); }

// Flipper-style status bar: title left, battery right, separator line.
inline void header(const char* title) {
    const Palette& p = theme();
    M5.Display.fillRect(0, 0, SCREEN_W, HEADER_H, p.bg);
    M5.Display.setFont(&fonts::Font0);
    M5.Display.setTextSize(1);
    M5.Display.setTextColor(p.text, p.bg);
    M5.Display.setTextDatum(middle_left);
    M5.Display.drawString(title, 4, HEADER_H / 2 - 1);

    int lvl = M5.Power.getBatteryLevel();
    if (lvl >= 0) {
        // little battery glyph
        int bx = SCREEN_W - 26, by = 4, bw = 20, bh = 8;
        M5.Display.drawRect(bx, by, bw, bh, p.text);
        M5.Display.fillRect(bx + bw, by + 2, 2, bh - 4, p.text);
        int fillw = (bw - 2) * lvl / 100;
        uint16_t bc = (lvl <= 20 && p.warn != p.bg) ? p.warn : p.text;
        M5.Display.fillRect(bx + 1, by + 1, fillw, bh - 2, bc);
    }
    M5.Display.drawFastHLine(0, HEADER_H - 1, SCREEN_W, p.accent);
}

inline void footer(const char* nextLbl, const char* selLbl, const char* backLbl) {
    const Palette& p = theme();
    int y = SCREEN_H - FOOTER_H;
    M5.Display.fillRect(0, y, SCREEN_W, FOOTER_H, p.bg);
    M5.Display.drawFastHLine(0, y, SCREEN_W, p.accent);
    M5.Display.setFont(&fonts::Font0);
    M5.Display.setTextSize(1);
    M5.Display.setTextColor(p.textDim, p.bg);
    M5.Display.setTextDatum(middle_left);

    auto show = [](const char* s) { return s && s[0] && !(s[0]=='-' && s[1]==0); };
    char line[56]; line[0] = 0;
    if (show(nextLbl)) { strcat(line, "B:");  strncat(line, nextLbl, 14); strcat(line, "  "); }
    if (show(selLbl))  { strcat(line, "OK:"); strncat(line, selLbl,  14); strcat(line, "  "); }
    if (show(backLbl)) { strcat(line, "<:");  strncat(line, backLbl, 14); }
    M5.Display.drawString(line, 4, y + FOOTER_H / 2);
}

inline void scrollbar(int count, int rows, int top) {
    if (count <= rows) return;
    const Palette& p = theme();
    uint16_t dim = (p.accentDim == p.bg) ? p.textDim : p.accentDim;
    int trackH = bodyHeight();
    int thumbH = max(8, trackH * rows / count);
    int thumbY = bodyTop() + (trackH - thumbH) * top / (count - rows);
    M5.Display.fillRect(SCREEN_W - 3, bodyTop(), 3, trackH, dim);
    M5.Display.fillRect(SCREEN_W - 3, thumbY, 3, thumbH, p.accent);
    // arrows: filled when there is more content that way
    int ax = SCREEN_W - 9;
    if (top > 0)
        M5.Display.fillTriangle(ax, bodyTop()+5, ax+5, bodyTop()+5, ax+2, bodyTop(), p.accent);
    if (top < count - rows)
        M5.Display.fillTriangle(ax, bodyBottom()-5, ax+5, bodyBottom()-5, ax+2, bodyBottom(), p.accent);
}

// Full list with per-row icons (used by menus).
template <typename LabelFn, typename IcoFn>
inline void listIco(int count, int sel, LabelFn getLabel, IcoFn getIco) {
    const Palette& p = theme();
    int rows = bodyHeight() / ROW_H; if (rows < 1) rows = 1;
    int top = 0;
    if (count > rows) { top = sel - rows/2; if (top<0) top=0;
                        if (top > count-rows) top = count-rows; }
    M5.Display.fillRect(0, bodyTop(), SCREEN_W, bodyHeight() + 1, p.bg);
    M5.Display.setFont(&fonts::Font0);
    M5.Display.setTextSize(1);
    M5.Display.setTextDatum(middle_left);

    if (count == 0) {
        M5.Display.setTextColor(p.textDim, p.bg);
        M5.Display.setTextDatum(middle_center);
        M5.Display.drawString("- empty -", SCREEN_W/2, bodyTop() + bodyHeight()/2);
        return;
    }
    uint16_t iconOff = (p.accent == p.bg) ? p.text : p.accent;  // color pop
    for (int r = 0; r < rows && (top + r) < count; ++r) {
        int i = top + r, y = bodyTop() + r * ROW_H;
        bool on = (i == sel);
        uint16_t fg = on ? p.bg : p.text;
        uint16_t bgc = on ? p.accent : p.bg;
        if (on) M5.Display.fillRoundRect(1, y + 1, SCREEN_W - 5, ROW_H - 2, 3, p.accent);
        int tx = 6;
        Ico ic = getIco(i);
        if (ic != Ico::None) {
            Icons::draw(5, y + (ROW_H - 11)/2, ic, on ? fg : iconOff);
            tx = 21;
        }
        M5.Display.setTextColor(fg, bgc);
        M5.Display.drawString(getLabel(i), tx, y + ROW_H/2);
        if (on) {   // Flipper-style "open" chevron at the right edge
            int cx = SCREEN_W - 11, cy = y + ROW_H/2;
            M5.Display.fillTriangle(cx, cy-3, cx, cy+3, cx+4, cy, p.bg);
        }
    }
    scrollbar(count, rows, top);
}

// List without icons.
template <typename LabelFn>
inline void list(int count, int sel, LabelFn getLabel) {
    listIco(count, sel, getLabel, [](int){ return Ico::None; });
}

// Centered status / confirmation screen.
inline void banner(const char* title, const char* line1,
                   const char* line2 = nullptr, uint16_t color = 0) {
    const Palette& p = theme();
    if (!color) color = p.text;
    clear();
    M5.Display.setFont(&fonts::Font0);
    M5.Display.setTextDatum(middle_center);
    M5.Display.setTextColor(color, p.bg);
    M5.Display.setTextSize(2);
    M5.Display.drawString(title, SCREEN_W/2, 42);
    M5.Display.setTextSize(1);
    M5.Display.setTextColor(p.text, p.bg);
    if (line1) M5.Display.drawString(line1, SCREEN_W/2, 76);
    if (line2) M5.Display.drawString(line2, SCREEN_W/2, 94);
}

} // namespace UI
