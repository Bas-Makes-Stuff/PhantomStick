// =============================================================================
//  LogViewerApp.h  -  Scrollable viewer for a LittleFS log file.
//     BtnA(hold) clears the file.
// =============================================================================
#pragma once
#include "core/App.h"
#include "ui/UI.h"
#include "core/Storage.h"

class LogViewerApp : public App {
public:
    LogViewerApp(const char* title_, const char* path) : _path(path) { title = title_; }

    void onEnter() override { load(); }

    App* tick(Btn b) override {
        switch (b) {
            case Btn::Back: return BACK;
            case Btn::Next: if (_n){ _sel=(_sel+1)%_n; markDirty(); } return nullptr;
            case Btn::Select: if (_n){ _sel=(_sel+_n-1)%_n; markDirty(); } return nullptr;
            case Btn::Alt:  Storage::clear(_path); load(); return nullptr;
            default: return nullptr;
        }
    }

    void draw() override {
        char hdr[28]; snprintf(hdr, sizeof(hdr), "%s (%d)", title, _n);
        UI::header(hdr);
        UI::list(_n, _sel, [this](int i){ return _rows[i].c_str(); });
        UI::footer("Scroll", "Scroll", "Back");
        if (_n == 0) {
            const Palette& p = theme();
            M5.Display.setTextColor(p.textDim, p.bg);
            M5.Display.setTextDatum(bottom_center);
            M5.Display.drawString("hold OK to clear", SCREEN_W/2, UI::bodyBottom());
        }
    }

private:
    void load() {
        int total = Storage::countLines(_path);
        _n = 0;
        // keep the most recent MAX rows
        int start = total > MAX ? total - MAX : 0;
        for (int i = start; i < total && _n < MAX; ++i) {
            String l = Storage::readLine(_path, i);
            if (l.length()) _rows[_n++] = l;
        }
        _sel = _n ? _n - 1 : 0;
        markDirty();
    }

    static constexpr int MAX = 60;
    const char* _path;
    String _rows[MAX];
    int _n = 0, _sel = 0;
};
