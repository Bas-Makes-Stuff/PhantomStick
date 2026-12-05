// =============================================================================
//  AppManager.h  -  Owns the app stack, drives the main loop, and auto-dims
//                   the backlight after an idle period (restored on input).
// =============================================================================
#pragma once
#include <vector>
#include "App.h"
#include "Settings.h"

class AppManager {
public:
    void push(App* a) {
        if (!a) return;
        _stack.push_back(a);
        a->onEnter();
        a->markDirty();
    }

    void pop() {
        if (_stack.size() <= 1) return;   // never pop the root menu
        App* a = _stack.back();
        a->onExit();
        delete a;
        _stack.pop_back();
        _stack.back()->onEnter();         // let parent refresh state
        _stack.back()->markDirty();
    }

    App* top() { return _stack.empty() ? nullptr : _stack.back(); }

    // Run one iteration: poll input, tick, draw if needed, manage auto-dim.
    void loop() {
        App* a = top();
        if (!a) return;

        Btn b = Input::poll();

        if (b != Btn::None) {
            _lastActivity = millis();
            if (_dimmed) { M5.Display.setBrightness(settings.brightness); _dimmed = false; }
        } else if (!_dimmed && settings.dimSec > 0 &&
                   millis() - _lastActivity > (uint32_t)settings.dimSec * 1000UL) {
            M5.Display.setBrightness(8);
            _dimmed = true;
        }

        App* r = a->tick(b);

        if (r == App::BACK) {
            pop();
        } else if (r != nullptr) {
            push(r);
        }

        a = top();
        if (a && a->consumeDirty()) a->draw();
    }

private:
    std::vector<App*> _stack;
    uint32_t _lastActivity = 0;
    bool     _dimmed = false;
};
