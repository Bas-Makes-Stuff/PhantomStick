// =============================================================================
//  DesktopApp.h  -  Idle home screen: status bar + big phantom + speech bubble
//                   + XP bar. Press OK to open the main menu. Root app.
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
        if (now - _tAnim > 180) {
            _tAnim = now;
            _frame++;
            _blink = (_frame % 22) >= 20;
            markDirty();
        }
        if (now - _tLine > 3500) {
            _tLine = now;
            _line = (_line + 1) % LINES;
            markDirty();
        }
        return nullptr;
    }

    void draw() override {
        const Palette& p = theme();

        // bubble + ghost geometry
        const int bx = 100, by = 44, bw = 134, bh = 34;   // speech bubble
        const int gcx = 54, gbaseY = 104;                  // ghost

        if (_full) {
            UI::clear();
            UI::header(FW_NAME);

            // bubble outline + left tail (pointing at the ghost)
            M5.Display.drawRoundRect(bx, by, bw, bh, 7, p.accent);
            M5.Display.fillTriangle(bx, by + 14, bx - 9, by + 20, bx, by + 26, p.bg);
            M5.Display.drawLine(bx, by + 14, bx - 9, by + 20, p.accent);
            M5.Display.drawLine(bx - 9, by + 20, bx, by + 26, p.accent);

            // bottom strip: level + hint + XP bar
            M5.Display.setFont(UI_FONT_SMALL);
            M5.Display.setTextSize(1);
            char lv[10]; snprintf(lv, sizeof(lv), "Lv %d", settings.level());
            M5.Display.setTextColor(p.text, p.bg);
            M5.Display.setTextDatum(middle_left);
            M5.Display.drawString(lv, 6, 110);
            M5.Display.setTextColor(p.textDim, p.bg);
            M5.Display.setTextDatum(middle_right);
            M5.Display.drawString("OK: Menu", SCREEN_W - 6, 110);

            drawXpBar(p);
            _full = false;
        }

        // --- dynamic: ghost (bob + blink) ---
        M5.Display.fillRect(gcx - 32, by, 64, 64, p.bg);
        int bob = (_frame % 22 < 11) ? 0 : 2;
        Icons::mascot(gcx, gbaseY + bob, p.text, p.bg, _blink, 1.8f);

        // --- dynamic: bubble line ---
        M5.Display.fillRect(bx + 2, by + 2, bw - 4, bh - 4, p.bg);
        M5.Display.setFont(UI_FONT_BODY);
        M5.Display.setTextSize(1);
        M5.Display.setTextDatum(middle_center);
        M5.Display.setTextColor(p.text, p.bg);
        M5.Display.drawString(LINES_TXT[_line], bx + bw / 2, by + bh / 2);
        M5.Display.setFont(UI_FONT_SMALL);
    }

private:
    void drawXpBar(const Palette& p) {
        int L = settings.level();
        uint32_t base = 16u*(L-1)*(L-1), next = 16u*L*L;
        float frac = next > base ? (float)(settings.xp - base)/(next - base) : 0;
        if (frac < 0) frac = 0; if (frac > 1) frac = 1;
        int x = 6, y = 121, w = SCREEN_W - 12, h = 9;
        M5.Display.drawRoundRect(x, y, w, h, 3, p.accent);
        M5.Display.fillRoundRect(x + 2, y + 2, (int)((w - 4) * frac), h - 4, 2, p.accent);
    }

    static constexpr int LINES = 8;
    static constexpr const char* LINES_TXT[LINES] = {
        "boo!", "hack time?", "ready!", "feed me wifi",
        "sniff sniff", "got packets?", "spooky", "hungry"
    };

    MenuFactory _mk;
    uint32_t _tAnim = 0, _tLine = 0;
    int  _frame = 0, _line = 0;
    bool _blink = false;
    bool _full  = true;
};
