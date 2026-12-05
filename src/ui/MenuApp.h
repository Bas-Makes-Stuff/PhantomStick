// =============================================================================
//  MenuApp.h  -  Flipper-style list menu. Each item has an icon + label and a
//                factory that builds the App to push when selected.
//                Items with a `key` can be starred as a favorite: hold BtnB.
// =============================================================================
#pragma once
#include <vector>
#include <functional>
#include "core/App.h"
#include "ui/UI.h"
#include "core/Settings.h"

class MenuApp : public App {
public:
    using Factory = std::function<App*()>;

    struct Item {
        String      label;
        Ico         icon;
        Factory     make;         // may be null for a disabled/info row
        const char* key = nullptr; // stable id for favoriting; null = not favoritable
    };

    explicit MenuApp(const char* t) { title = t; }

    MenuApp& add(const String& label, Ico icon, Factory f, const char* key = nullptr) {
        _items.push_back({label, icon, f, key});
        return *this;
    }

    void onEnter() override { markDirty(); }

    App* tick(Btn b) override {
        switch (b) {
            case Btn::Back:   return BACK;
            case Btn::Next:
                if (!_items.empty()) {
                    _sel = (_sel + 1) % _items.size();
                    click(); markDirty();
                }
                return nullptr;
            case Btn::Alt:   // hold BtnA = scroll backwards (handy on 2 buttons)
                if (!_items.empty()) {
                    _sel = (_sel + _items.size() - 1) % _items.size();
                    click(); markDirty();
                }
                return nullptr;
            case Btn::Fav:   // hold BtnB = toggle quick-launch favorite
                if (!_items.empty() && _items[_sel].key) {
                    settings.toggleFavorite(_items[_sel].key);
                    if (settings.sound) M5.Speaker.tone(settings.isFavorite(_items[_sel].key) ? 3000 : 1800, 30);
                    markDirty();
                }
                return nullptr;
            case Btn::Select:
                if (!_items.empty() && _items[_sel].make) {
                    click();
                    settings.addXp(3);     // feed the phantom pet
                    return _items[_sel].make();
                }
                return nullptr;
            default: return nullptr;
        }
    }

    void draw() override {
        UI::header(title);
        if (!_items.empty()) {              // position counter, left of battery
            const Palette& p = theme();
            char pos[12]; snprintf(pos, sizeof(pos), "%d/%d",
                                   _sel + 1, (int)_items.size());
            M5.Display.setFont(&fonts::Font0); M5.Display.setTextSize(1);
            M5.Display.setTextColor(p.textDim, p.bg);
            M5.Display.setTextDatum(middle_right);
            M5.Display.drawString(pos, SCREEN_W - 30, UI::HEADER_H/2 - 1);
        }
        UI::listIco((int)_items.size(), _sel,
                    [this](int i){
                        static char buf[40];
                        const Item& it = _items[i];
                        if (it.key && settings.isFavorite(it.key)) {
                            snprintf(buf, sizeof(buf), "*%s", it.label.c_str());
                            return (const char*)buf;
                        }
                        return it.label.c_str();
                    },
                    [this](int i){ return _items[i].icon; });
        UI::footer("Down", "Open", "Back");
    }

protected:
    static void click() {
        if (settings.sound) M5.Speaker.tone(2600, 10);
    }

    std::vector<Item> _items;
    int _sel = 0;
};
