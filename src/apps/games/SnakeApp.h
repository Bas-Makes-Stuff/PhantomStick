// =============================================================================
//  SnakeApp.h  -  Classic snake. Two-button control: BtnB turns right,
//                 BtnA turns left. Speeds up as you grow.
// =============================================================================
#pragma once
#include <vector>
#include "core/App.h"
#include "ui/UI.h"
#include "core/Settings.h"

class SnakeApp : public App {
public:
    SnakeApp() { title = "Snake"; }

    void onEnter() override { reset(); }

    App* tick(Btn b) override {
        if (b == Btn::Back) return BACK;
        if (_dead) {
            if (b == Btn::Select) { reset(); }
            return nullptr;
        }
        if (b == Btn::Next)   turn(+1);   // right
        if (b == Btn::Select) turn(-1);   // left
        if (millis() - _t >= (uint32_t)_speed) { _t = millis(); step(); }
        return nullptr;
    }

    void draw() override {
        const Palette& p = theme();
        if (_dead) { drawDead(); return; }
        if (_full) {
            char h[20]; snprintf(h, sizeof(h), "Snake  %d", _score);
            UI::header(h);
            M5.Display.fillRect(0, UI::bodyTop(), SCREEN_W, UI::bodyHeight()+1, p.bg);
            for (auto& c : _body) cell(c.x, c.y, p.text);
            cell(_food.x, _food.y, p.accent == p.bg ? p.text : p.accent);
            UI::footer("Right", "Left", "Back");
            _full = false;
        }
    }

private:
    struct Pt { int8_t x, y; };
    static constexpr int CELL = 7;

    int cols() const { return SCREEN_W / CELL; }
    int rows() const { return UI::bodyHeight() / CELL; }
    int ox()   const { return (SCREEN_W - cols()*CELL) / 2; }
    int oy()   const { return UI::bodyTop() + 1; }

    void cell(int x, int y, uint16_t col) {
        M5.Display.fillRect(ox() + x*CELL, oy() + y*CELL, CELL-1, CELL-1, col);
    }

    void reset() {
        _body.clear();
        int cx = cols()/2, cy = rows()/2;
        _body.push_back({(int8_t)cx, (int8_t)cy});
        _body.push_back({(int8_t)(cx-1), (int8_t)cy});
        _body.push_back({(int8_t)(cx-2), (int8_t)cy});
        _dx = 1; _dy = 0; _score = 0; _speed = 150; _dead = false;
        placeFood();
        _full = true; _t = millis();
        markDirty();
    }

    void turn(int dir) {       // dir +1 = clockwise, -1 = counter-clockwise
        int ndx, ndy;
        if (dir > 0) { ndx = -_dy; ndy = _dx; }
        else         { ndx =  _dy; ndy = -_dx; }
        _dx = ndx; _dy = ndy;
    }

    void placeFood() {
        while (true) {
            Pt f{ (int8_t)(esp_random()%cols()), (int8_t)(esp_random()%rows()) };
            bool on = false;
            for (auto& c : _body) if (c.x==f.x && c.y==f.y) { on=true; break; }
            if (!on) { _food = f; return; }
        }
    }

    void step() {
        const Palette& p = theme();
        Pt head{ (int8_t)(_body.front().x + _dx), (int8_t)(_body.front().y + _dy) };

        if (head.x < 0 || head.y < 0 || head.x >= cols() || head.y >= rows()) {
            die(); return;
        }
        for (auto& c : _body) if (c.x==head.x && c.y==head.y) { die(); return; }

        bool grew = (head.x==_food.x && head.y==_food.y);
        _body.insert(_body.begin(), head);
        cell(head.x, head.y, p.text);

        if (grew) {
            _score++;
            if (_speed > 55) _speed -= 6;
            if (settings.sound) M5.Speaker.tone(3000, 15);
            placeFood();
            cell(_food.x, _food.y, p.accent == p.bg ? p.text : p.accent);
            char h[20]; snprintf(h, sizeof(h), "Snake  %d", _score);
            UI::header(h);
        } else {
            Pt tail = _body.back();
            _body.pop_back();
            cell(tail.x, tail.y, p.bg);
        }
    }

    void die() {
        _dead = true;
        if (settings.sound) M5.Speaker.tone(200, 200);
        markDirty();
    }

    void drawDead() {
        const Palette& p = theme();
        UI::clear();
        M5.Display.setFont(&fonts::Font0);
        M5.Display.setTextDatum(middle_center);
        M5.Display.setTextColor(p.text, p.bg);
        M5.Display.setTextSize(2);
        M5.Display.drawString("GAME OVER", SCREEN_W/2, 44);
        M5.Display.setTextSize(1);
        char s[20]; snprintf(s, sizeof(s), "Score: %d", _score);
        M5.Display.drawString(s, SCREEN_W/2, 74);
        M5.Display.setTextColor(p.textDim, p.bg);
        M5.Display.drawString("OK: retry   <: exit", SCREEN_W/2, 96);
    }

    std::vector<Pt> _body;
    Pt   _food{0,0};
    int  _dx = 1, _dy = 0, _score = 0, _speed = 150;
    bool _dead = false, _full = true;
    uint32_t _t = 0;
};
