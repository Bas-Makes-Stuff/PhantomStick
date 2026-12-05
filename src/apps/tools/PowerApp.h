// =============================================================================
//  PowerApp.h  -  Power off / restart / deep sleep.
// =============================================================================
#pragma once
#include "core/App.h"
#include "ui/UI.h"

class PowerApp : public App {
public:
    PowerApp() { title = "Power"; }

    App* tick(Btn b) override {
        switch (b) {
            case Btn::Back:   return BACK;
            case Btn::Next:   _sel = (_sel+1)%COUNT; markDirty(); return nullptr;
            case Btn::Select: act(); return nullptr;
            default: return nullptr;
        }
    }

    void draw() override {
        UI::header("Power");
        UI::listIco(COUNT, _sel,
            [](int i){ static const char* n[COUNT]={"Power Off","Restart","Sleep 30s"};
                       return n[i]; },
            [](int){ return Ico::System; });
        UI::footer("Next", "Select", "Back");
    }

private:
    static constexpr int COUNT = 3;
    void act() {
        if (settings.sound) M5.Speaker.tone(1500, 120);
        delay(140);
        switch (_sel) {
            case 0: M5.Power.powerOff(); break;
            case 1: ESP.restart(); break;
            case 2: M5.Display.sleep(); M5.Power.deepSleep(30ULL*1000000ULL); break;
        }
    }
    int _sel = 0;
};
