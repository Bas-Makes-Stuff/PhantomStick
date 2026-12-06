// =============================================================================
//  BreakoutApp.h  -  Brick breaker. BtnB moves the paddle right, BtnA left.
//                    Clear every brick to win; don't drop the ball.
// =============================================================================
#pragma once
#include "core/App.h"
#include "ui/UI.h"
#include "core/Settings.h"

class BreakoutApp : public App {
public:
    BreakoutApp() { title = "Breakout"; }

    void onEnter() override { reset(); }

    App* tick(Btn b) override {
        if (b == Btn::Back) return BACK;
        if (_dead || _win) { if (b == Btn::Select) reset(); return nullptr; }
        if (b == Btn::Next)   movePaddle(+PAD_STEP);
        if (b == Btn::Select) movePaddle(-PAD_STEP);
        uint32_t now = millis();
        if (now - _t >= (uint32_t)_frameMs) { _t = now; stepBall(); }
        return nullptr;
    }

    void draw() override {
        const Palette& p = theme();
        if (_dead) { over("GAME OVER", "ball lost"); return; }
        if (_win)  { over("YOU WIN!", "all bricks cleared"); return; }
        if (_full) {
            char h[20]; snprintf(h, sizeof(h), "Breakout  %d", _score);
            UI::header(h);
            M5.Display.fillRect(0, UI::bodyTop(), SCREEN_W, UI::bodyHeight() + 1, p.bg);
            drawAllBricks();
            drawPaddle(p.text);
            drawBall(ballColor());
            UI::footer("Right", "Left", "Back");
            _full = false;
        }
    }

private:
    static constexpr int COLS = 11, ROWS = 4;
    static constexpr int PAD_W = 34, PAD_H = 4, PAD_STEP = 16, BALL = 4;

    int   _brickW = 21, _brickH = 8, _top = 24;
    bool  _brick[ROWS][COLS];
    int   _px = 0, _score = 0, _left = 0;
    float _bx = 0, _by = 0, _vx = 1.4f, _vy = -1.6f;
    bool  _dead = false, _win = false, _full = true;
    uint32_t _t = 0; int _frameMs = 22;

    int areaTop() { return UI::bodyTop() + 1; }
    int areaBot() { return UI::bodyBottom(); }
    int padY()    { return areaBot() - PAD_H - 1; }
    uint16_t ballColor() { const Palette& p = theme(); return p.accent == p.bg ? p.text : p.accent; }

    void drawBall(uint16_t col)   { M5.Display.fillRect((int)_bx, (int)_by, BALL, BALL, col); }
    void drawPaddle(uint16_t col) { M5.Display.fillRoundRect(_px, padY(), PAD_W, PAD_H, 2, col); }
    void drawBrick(int r, int c, uint16_t col) {
        M5.Display.fillRoundRect(c*_brickW + 1, _top + r*(_brickH+2), _brickW - 2, _brickH, 2, col);
    }
    void drawAllBricks() {
        const Palette& p = theme();
        for (int r = 0; r < ROWS; ++r)
            for (int c = 0; c < COLS; ++c)
                if (_brick[r][c]) drawBrick(r, c, r < 2 ? (p.accent==p.bg?p.text:p.accent) : p.text);
    }

    void reset() {
        _brickW = SCREEN_W / COLS;
        _top    = areaTop() + 4;
        for (int r = 0; r < ROWS; ++r) for (int c = 0; c < COLS; ++c) _brick[r][c] = true;
        _left = ROWS * COLS;
        _px = (SCREEN_W - PAD_W) / 2;
        _bx = SCREEN_W / 2; _by = padY() - 10;
        _vx = 1.4f; _vy = -1.7f;
        _score = 0; _dead = _win = false; _frameMs = 22; _full = true; _t = millis();
        markDirty();
    }

    void movePaddle(int d) {
        const Palette& p = theme();
        drawPaddle(p.bg);                       // erase at old spot
        _px += d;
        if (_px < 0) _px = 0;
        if (_px > SCREEN_W - PAD_W) _px = SCREEN_W - PAD_W;
        drawPaddle(p.text);
    }

    void stepBall() {
        const Palette& p = theme();
        drawBall(p.bg);                         // erase
        _bx += _vx; _by += _vy;
        if (_bx < 0)             { _bx = 0;             _vx = -_vx; }
        if (_bx > SCREEN_W-BALL) { _bx = SCREEN_W-BALL; _vx = -_vx; }
        if (_by < areaTop())     { _by = areaTop();     _vy = -_vy; }

        // paddle bounce (with angle based on where it hits)
        if (_vy > 0 && _by+BALL >= padY() && _by+BALL <= padY()+PAD_H+2 &&
            _bx+BALL >= _px && _bx <= _px+PAD_W) {
            _vy = -_vy;
            float hit = ((_bx + BALL/2.0f) - (_px + PAD_W/2.0f)) / (PAD_W/2.0f);
            _vx = hit * 2.0f;
            if (_vx > -0.4f && _vx < 0.4f) _vx = (_vx < 0 ? -0.7f : 0.7f);
            if (settings.sound) M5.Speaker.tone(2200, 12);
        }

        // brick hit
        int cx = (int)(_bx + BALL/2), cy = (int)(_by + BALL/2);
        if (cy >= _top && cy < _top + ROWS*(_brickH+2)) {
            int r = (cy - _top) / (_brickH + 2), c = cx / _brickW;
            if (r >= 0 && r < ROWS && c >= 0 && c < COLS && _brick[r][c]) {
                _brick[r][c] = false; _left--; _score += 10;
                drawBrick(r, c, p.bg);
                _vy = -_vy;
                if (settings.sound) M5.Speaker.tone(3000, 12);
                char h[20]; snprintf(h, sizeof(h), "Breakout  %d", _score); UI::header(h);
                if (_left <= 0) { _win = true; markDirty(); return; }
            }
        }

        if (_by > areaBot()) { _dead = true; if (settings.sound) M5.Speaker.tone(180, 200); markDirty(); return; }
        drawBall(ballColor());
    }

    void over(const char* msg, const char* sub) {
        const Palette& p = theme();
        UI::banner(msg, sub);
        char s[28]; snprintf(s, sizeof(s), "Score %d    OK: retry", _score);
        M5.Display.setFont(UI_FONT_SMALL);
        M5.Display.setTextDatum(middle_center);
        M5.Display.setTextColor(p.textDim, p.bg);
        M5.Display.drawString(s, SCREEN_W/2, SCREEN_H - 10);
    }
};
