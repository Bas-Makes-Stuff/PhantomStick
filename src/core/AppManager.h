// =============================================================================
//  AppManager.h  -  Owns the app stack and drives the main loop.
// =============================================================================
#pragma once
#include <vector>
#include "App.h"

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

    // Run one iteration: poll input, tick, draw if needed.
    void loop() {
        App* a = top();
        if (!a) return;

        Btn b = Input::poll();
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
};
