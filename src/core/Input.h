// =============================================================================
//  Input.h  -  Unified button events for a 3-button device.
//
//  Navigation model (2 usable face buttons + power button):
//     BtnB  (side)  short  -> NEXT   (move selection / cycle option)
//     BtnB  (side)  HOLD   -> FAV    (toggle quick-launch favorite)
//     BtnA  (front) short  -> SELECT (enter / confirm / toggle)
//     BtnA  (front) HOLD   -> ALT    (secondary action, e.g. "start/stop")
//     PWR   button  short  -> BACK   (leave current screen)
//
//  Call Input::begin() once from setup() to set the hold threshold.
// =============================================================================
#pragma once
#include <M5Unified.h>
#include "config.h"

enum class Btn : uint8_t { None, Next, Select, Alt, Back, Fav };

class Input {
public:
    static void begin() {
        M5.BtnA.setHoldThresh(UI_LONG_PRESS_MS);
        M5.BtnB.setHoldThresh(UI_LONG_PRESS_MS);
    }

    // Poll the hardware once per frame and return a single logical event.
    static Btn poll() {
        M5.update();

        if (M5.BtnPWR.wasClicked()) return Btn::Back;
        if (M5.BtnA.wasHold())      return Btn::Alt;
        if (M5.BtnB.wasHold())      return Btn::Fav;
        if (M5.BtnA.wasClicked())   return Btn::Select;
        if (M5.BtnB.wasClicked())   return Btn::Next;

        return Btn::None;
    }
};
