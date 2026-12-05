// =============================================================================
//  SettingsApp.h  -  Theme / brightness / sound, applied live and persisted.
// =============================================================================
#pragma once
#include "core/App.h"
#include "ui/UI.h"
#include "core/Settings.h"

class SettingsApp : public App {
public:
    SettingsApp() { title = "Settings"; }

    void onExit() override { settings.save(); }

    App* tick(Btn b) override {
        switch (b) {
            case Btn::Back:   return BACK;
            case Btn::Next:   _sel = (_sel + 1) % COUNT; markDirty(); return nullptr;
            case Btn::Select: change(+1); markDirty(); return nullptr;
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
    static constexpr int COUNT = 3;

    const char* rowText(int i) {
        static char buf[32];
        switch (i) {
            case 0: snprintf(buf, sizeof(buf), "Theme: %s", THEME_NAMES[settings.theme]); break;
            case 1: snprintf(buf, sizeof(buf), "Bright: %d", settings.brightness); break;
            default:snprintf(buf, sizeof(buf), "Sound: %s", settings.sound ? "ON" : "OFF"); break;
        }
        return buf;
    }

    void change(int dir) {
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
            default:
                settings.sound = !settings.sound;
                if (settings.sound) M5.Speaker.tone(2600, 20);
                break;
        }
    }

    int _sel = 0;
};
