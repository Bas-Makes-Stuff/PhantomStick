// =============================================================================
//  DinoApp.h  -  One-button endless runner. Press either face button to jump
//               the phantom over the cacti. Speeds up the longer you survive.
// =============================================================================
#pragma once
#include <vector>
#include "core/App.h"
#include "ui/UI.h"
#include "core/Settings.h"

class DinoApp : public App {
public:
    DinoApp() { title = "Dino Run"; }

    void onEnter() override { reset(); }

    App* tick(Btn b) override {
        if (b == Btn::Back) return BACK;
        if (_dead) { if (b == Btn::Select || b == Btn::Next) reset(); return nullptr; }
        if ((b == Btn::Select || b == Btn::Next) && _onGround) {
            _vy = -JUMP; _onGround = false;
            if (settings.sound) M5.Speaker.tone(2600, 18);
        }
        uint32_t now = millis();
        if (now - _t >= (uint32_t)_frameMs) { _t = now; step(); markDirty(); }
        return nullptr;
    }

    void draw() override { if (_dead) { over(); return; } render(); }

private:
    struct Obs { int x, h; };
    static constexpr int   DINO_X = 26, DINO_W = 16, DINO_H = 18;
    static constexpr float JUMP = 4.6f, GRAV = 0.42f;

    std::vector<Obs> _obs;
    float _dinoY = 0, _vy = 0;
    bool  _onGround = true, _dead = false, _full = true;
    int   _score = 0, _spd = 3, _spawn = 0, _frameMs = 28;
    uint32_t _t = 0;

    int groundY() { return UI::bodyBottom() - 2; }
    int dinoTop() { return groundY() - DINO_H; }

    void reset() {
        _obs.clear();
        _dinoY = dinoTop(); _vy = 0; _onGround = true;
        _score = 0; _spd = 3; _spawn = 0; _dead = false; _full = true; _frameMs = 28; _t = millis();
        markDirty();
    }

    void step() {
        _vy += GRAV; _dinoY += _vy;
        if (_dinoY >= dinoTop()) { _dinoY = dinoTop(); _vy = 0; _onGround = true; }

        for (auto& o : _obs) o.x -= _spd;
        while (!_obs.empty() && _obs.front().x < -22) {
            _obs.erase(_obs.begin());
            _score++;
            if (_score % 8 == 0 && _frameMs > 16) _frameMs--;     // speed up
            if (settings.sound) M5.Speaker.tone(2000, 10);
        }

        if (--_spawn <= 0) {
            int rightmost = _obs.empty() ? 0 : _obs.back().x;
            if (_obs.empty() || rightmost < SCREEN_W - 64) {
                _obs.push_back({ SCREEN_W + 4, (int)(12 + esp_random() % 12) });
                _spawn = (60 + (int)(esp_random() % 70)) / _spd + 6;
            } else {
                _spawn = 4;
            }
        }

        int dL = DINO_X, dR = DINO_X + DINO_W, dT = (int)_dinoY, dB = (int)_dinoY + DINO_H;
        for (auto& o : _obs) {
            int oL = o.x, oR = o.x + 8, oT = groundY() - o.h, oB = groundY();
            if (dR > oL && dL < oR && dB > oT && dT < oB) {
                _dead = true;
                if (settings.sound) M5.Speaker.tone(160, 220);
                markDirty();
                return;
            }
        }
    }

    void render() {
        const Palette& p = theme();
        if (_full) { UI::header("Dino Run"); UI::footer("Jump", "Jump", "Back"); _full = false; }
        int top = UI::bodyTop() + 1, h = groundY() - top + 6;
        M5.Display.fillRect(0, top, SCREEN_W, h, p.bg);

        uint16_t fg = (p.accent == p.bg) ? p.text : p.accent;
        M5.Display.drawFastHLine(0, groundY() + 1, SCREEN_W, fg);

        // phantom runner
        M5.Display.fillRoundRect(DINO_X, (int)_dinoY, DINO_W, DINO_H, 4, p.text);
        M5.Display.fillRect(DINO_X + DINO_W - 5, (int)_dinoY + 4, 2, 2, p.bg);   // eye

        for (auto& o : _obs)
            M5.Display.fillRoundRect(o.x, groundY() - o.h, 8, o.h, 2, fg);

        M5.Display.setFont(UI_FONT_SMALL);
        M5.Display.setTextDatum(top_right);
        M5.Display.setTextColor(p.text, p.bg);
        char s[12]; snprintf(s, sizeof(s), "%d", _score);
        M5.Display.drawString(s, SCREEN_W - 4, top + 1);
    }

    void over() {
        const Palette& p = theme();
        UI::banner("GAME OVER", nullptr);
        char s[20]; snprintf(s, sizeof(s), "Score %d", _score);
        M5.Display.setFont(UI_FONT_BODY);
        M5.Display.setTextDatum(middle_center);
        M5.Display.setTextColor(p.text, p.bg);
        M5.Display.drawString(s, SCREEN_W/2, 90);
        M5.Display.setFont(UI_FONT_SMALL);
        M5.Display.setTextColor(p.textDim, p.bg);
        M5.Display.drawString("OK: retry   <: exit", SCREEN_W/2, 112);
    }
};
