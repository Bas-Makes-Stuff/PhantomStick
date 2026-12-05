// =============================================================================
//  DesktopApp.h  -  Flipper-style idle screen: status bar + mascot + hint.
//                   Press OK to open the main menu. This is the root app.
// =============================================================================
#pragma once
#include <functional>
#include "core/App.h"
#include "ui/UI.h"
#include "ui/Icons.h"

class DesktopApp : public App {
public:
    using MenuFactory = std::function<App*()>;

    explicit DesktopApp(MenuFactory mk) : _mk(mk) { title = FW_NAME; }

    void onEnter() override { _full = true; markDirty(); }

    App* tick(Btn b) override {
        if (b == Btn::Select || b == Btn::Next) return _mk ? _mk() : nullptr;

        uint32_t now = millis();
        if (now - _tAnim > 180) {            // blink / bob animation
            _tAnim = now;
            _frame++;
            _blink = (_frame % 20) >= 18;
            markDirty();
        }
        if (now - _tLine > 3500) {           // cycle speech line
            _tLine = now;
            _line = (_line + 1) % LINES;
            markDirty();
        }
        return nullptr;
    }

    void draw() override {
        const Palette& p = theme();
        M5.Display.setFont(&fonts::Font0);
        M5.Display.setTextSize(1);

        const int bx = 108, by = 44, bw = 118, bh = 34;

        // --- static chrome: drawn once per entry (no full-screen wipe after) ---
        if (_full) {
            UI::clear();
            M5.Display.setTextDatum(middle_left);
            M5.Display.setTextColor(p.text, p.bg);
            M5.Display.drawString(FW_NAME, 4, 7);
            char lvtxt[10]; snprintf(lvtxt, sizeof(lvtxt), "Lv%d", settings.level());
            M5.Display.setTextColor(p.textDim, p.bg);
            M5.Display.drawString(lvtxt, 150, 7);
            int lvl = M5.Power.getBatteryLevel();
            if (lvl >= 0) {
                int gx = SCREEN_W - 26;
                M5.Display.drawRect(gx, 3, 20, 9, p.text);
                M5.Display.fillRect(gx + 20, 5, 2, 5, p.text);
                M5.Display.fillRect(gx + 1, 4, 18 * lvl / 100, 7, p.text);
            }
            M5.Display.drawFastHLine(0, 15, SCREEN_W, p.accent);

            // XP progress bar for the phantom pet
            {
                int L = settings.level();
                uint32_t base = 16u*(L-1)*(L-1), next = 16u*L*L;
                float frac = next > base ? (float)(settings.xp - base)/(next - base) : 0;
                if (frac < 0) frac = 0; if (frac > 1) frac = 1;
                int bx = 4, by = 19, bw = SCREEN_W - 8;
                M5.Display.drawRect(bx, by, bw, 4, p.accent);
                M5.Display.fillRect(bx+1, by+1, (int)((bw-2)*frac), 2, p.accent);
            }

            // speech bubble outline + tail (static)
            M5.Display.drawRoundRect(bx, by, bw, bh, 6, p.accent);
            M5.Display.fillTriangle(bx, by + 16, bx - 8, by + 20, bx, by + 24, p.bg);
            M5.Display.drawLine(bx, by + 16, bx - 8, by + 20, p.accent);
            M5.Display.drawLine(bx - 8, by + 20, bx, by + 24, p.accent);

            M5.Display.setTextColor(p.textDim, p.bg);
            M5.Display.setTextDatum(bottom_center);
            M5.Display.drawString("Press OK", SCREEN_W/2, SCREEN_H - 2);
            _full = false;
        }

        // --- dynamic: mascot region only (clear its box, redraw) ---
        M5.Display.fillRect(52, 64, 40, 52, p.bg);
        int bob = (_frame % 20 < 10) ? 0 : 2;
        Icons::mascot(70, 104 + bob, p.text, p.bg, _blink);

        // --- dynamic: speech line only (clear bubble interior, redraw) ---
        M5.Display.fillRect(bx + 2, by + 2, bw - 4, bh - 4, p.bg);
        M5.Display.setTextDatum(middle_center);
        M5.Display.setTextColor(p.text, p.bg);
        M5.Display.drawString(LINES_TXT[_line], bx + bw/2, by + bh/2);
    }

private:
    static constexpr int LINES = 9;
    static constexpr const char* LINES_TXT[LINES] = {
        "boo!", "hack time?", "...", "ready", "feed me wifi",
        "sniff sniff", "got packets?", "spooky", "zzz"
    };

    MenuFactory _mk;
    uint32_t _tAnim = 0, _tLine = 0;
    int  _frame = 0, _line = 0;
    bool _blink = false;
    bool _full  = true;
};
