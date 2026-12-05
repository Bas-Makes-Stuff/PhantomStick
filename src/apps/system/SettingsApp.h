// =============================================================================
//  SettingsApp.h  -  Theme / brightness / sound / auto-dim / PIN lock.
// =============================================================================
#pragma once
#include "core/App.h"
#include "ui/UI.h"
#include "core/Settings.h"
#include "PinEntryApp.h"

class SettingsApp : public App {
public:
    SettingsApp() { title = "Settings"; }

    void onExit() override { settings.save(); }

    App* tick(Btn b) override {
        switch (b) {
            case Btn::Back:   return BACK;
            case Btn::Next:   _sel = (_sel + 1) % COUNT; markDirty(); return nullptr;
            case Btn::Select: { App* r = change(+1); markDirty(); return r; }
            case Btn::Alt:    change(-1); markDirty(); return nullptr;
            default: return nullptr;
        }
    }

    void draw() override {
        UI::header("Settings");
        UI::list(COUNT, _sel, [this](int i){ return rowText(i); });
        UI::footer("Next", "+ / Edit", "Back");
    }

private:
    static constexpr int COUNT = 5;
    static constexpr uint16_t DIM_OPTS[] = {0, 15, 30, 60, 120, 300};
    static constexpr int DIM_N = (int)(sizeof(DIM_OPTS)/sizeof(DIM_OPTS[0]));

    const char* rowText(int i) {
        static char buf[32];
        switch (i) {
            case 0: snprintf(buf, sizeof(buf), "Theme: %s", THEME_NAMES[settings.theme]); break;
            case 1: snprintf(buf, sizeof(buf), "Bright: %d", settings.brightness); break;
            case 2: snprintf(buf, sizeof(buf), "Sound: %s", settings.sound ? "ON" : "OFF"); break;
            case 3:
                if (settings.dimSec == 0) snprintf(buf, sizeof(buf), "Auto-dim: OFF");
                else snprintf(buf, sizeof(buf), "Auto-dim: %ds", settings.dimSec);
                break;
            default: snprintf(buf, sizeof(buf), "PIN Lock: %s",
                              settings.pinEnabled ? "ON" : "OFF"); break;
        }
        return buf;
    }

    App* change(int dir) {
        switch (_sel) {
            case 0:
                settings.theme = (settings.theme + THEME_COUNT + dir) % THEME_COUNT;
                UI::clear();
                break;
            case 1: {
                int b = settings.brightness + dir * 15;
                if (b < 20)  b = 20;
                if (b > 255) b = 255;
                settings.brightness = b;
                M5.Display.setBrightness(b);
                break;
            }
            case 2:
                settings.sound = !settings.sound;
                if (settings.sound) M5.Speaker.tone(2600, 20);
                break;
            case 3: {
                int idx = 0;
                for (int i = 0; i < DIM_N; ++i) if (DIM_OPTS[i] == settings.dimSec) idx = i;
                idx = (idx + DIM_N + (dir > 0 ? 1 : -1)) % DIM_N;
                settings.dimSec = DIM_OPTS[idx];
                break;
            }
            default:
                if (dir > 0) {
                    if (settings.pinEnabled) { settings.disablePin(); }
                    else { return new PinEntryApp(PinEntryApp::SET_NEW); }
                }
                break;
        }
        return nullptr;
    }

    int _sel = 0;
};
