// =============================================================================
//  App.h  -  Base class for every screen/feature.
//
//  Lifecycle:  onEnter()  -> (tick/draw loop)  -> onExit()
//  A tick() returning a new App* pushes it; returning App::BACK pops.
// =============================================================================
#pragma once
#include <Arduino.h>
#include "Input.h"

class App {
public:
    virtual ~App() {}

    // Sentinel returned from tick() to request "pop this screen".
    static App* const BACK;

    const char* title = "App";

    virtual void onEnter() {}
    virtual void onExit()  {}

    // Handle one input event + run per-frame logic.
    // Return nullptr to stay, a new App* to push, or App::BACK to pop.
    virtual App* tick(Btn b) { if (b == Btn::Back) return BACK; return nullptr; }

    // Render. Called when markDirty() was requested (and once on enter).
    virtual void draw() {}

    void markDirty() { _dirty = true; }
    bool consumeDirty() { bool d = _dirty; _dirty = false; return d; }

private:
    bool _dirty = true;
};
