// =============================================================================
//  WebUIApp.h  -  Starts an AP + web server to:
//                 - view device info
//                 - browse / download captured logs
//                 - set the WiFi creds used for NTP sync
//                 - OTA firmware update (upload a new .bin from your phone)
// =============================================================================
#pragma once
#include "core/App.h"
#include "ui/UI.h"
#include "core/Settings.h"
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>
#include <Update.h>
#include <esp_system.h>

class WebUIApp : public App {
public:
    WebUIApp() { title = "Web UI"; }

    void onEnter() override {
        WiFi.mode(WIFI_AP);
        WiFi.softAP(_ssid, _pass, 6, 0, 4);
        routes();
        _http.begin();
        markDirty();
    }
    void onExit() override {
        _http.close();
        WiFi.softAPdisconnect(true);
        WiFi.mode(WIFI_OFF);
    }

    App* tick(Btn b) override {
        if (b == Btn::Back) return BACK;
        _http.handleClient();
        uint8_t n = WiFi.softAPgetStationNum();
        if (n != _clients) { _clients = n; markDirty(); }
        if (_ota != _otaShown) { _otaShown = _ota; markDirty(); }
        return nullptr;
    }

    void draw() override {
        const Palette& p = theme();
        UI::clear();
        UI::header("Web UI");
        M5.Display.setFont(&fonts::Font0); M5.Display.setTextSize(1);
        M5.Display.setTextDatum(top_left);
        int y = UI::bodyTop() + 3;
        auto row = [&](const char* k, const String& v) {
            M5.Display.setTextColor(p.textDim, p.bg); M5.Display.drawString(k, 6, y);
            M5.Display.setTextColor(p.text, p.bg);    M5.Display.drawString(v, 70, y);
            y += 13;
        };
        row("SSID", _ssid);
        row("Pass", _pass);
        row("URL", "http://" + WiFi.softAPIP().toString());
        row("Clients", String(_clients));
        if (_ota) {
            M5.Display.setTextColor(p.accent == p.bg ? p.text : p.accent, p.bg);
            M5.Display.drawString("OTA: flashing...", 6, y);
        }
        UI::footer(nullptr, nullptr, "Back");
    }

private:
    void routes() {
        _http.on("/", [this]() { _http.send(200, "text/html", index()); });

        serveFile("/portal",   "/portal.log");
        serveFile("/probes",   "/probes.log");
        serveFile("/wardrive", "/wardrive.log");
        serveFile("/eapol",    "/eapol.log");

        // --- WiFi creds (for NTP) --------------------------------------------
        _http.on("/save", HTTP_POST, [this]() {
            settings.saveWifi(_http.arg("ssid").c_str(), _http.arg("pass").c_str());
            _http.send(200, "text/html",
                       "<meta http-equiv=refresh content='1;url=/'>Saved.");
        });

        // --- OTA firmware update ---------------------------------------------
        _http.on("/update", HTTP_POST,
            [this]() {   // on complete
                _http.sendHeader("Connection", "close");
                _http.send(200, "text/html", Update.hasError()
                           ? "<h2>Update FAILED</h2>"
                           : "<h2>OK - rebooting...</h2>");
                delay(600);
                ESP.restart();
            },
            [this]() {   // on upload chunk
                HTTPUpload& up = _http.upload();
                if (up.status == UPLOAD_FILE_START) {
                    _ota = true;
                    Update.begin(UPDATE_SIZE_UNKNOWN);
                } else if (up.status == UPLOAD_FILE_WRITE) {
                    Update.write(up.buf, up.currentSize);
                } else if (up.status == UPLOAD_FILE_END) {
                    Update.end(true);
                }
            });

        _http.onNotFound([this]() { _http.send(404, "text/plain", "404"); });
    }

    void serveFile(const char* route, const char* path) {
        _http.on(route, [this, path]() {
            File f = LittleFS.open(path, FILE_READ);
            if (!f) { _http.send(200, "text/plain", "(empty)"); return; }
            _http.streamFile(f, "text/plain");
            f.close();
        });
    }

    String index() {
        String h; h.reserve(1400);
        h += F("<!doctype html><html><head><meta name=viewport "
               "content='width=device-width,initial-scale=1'><title>PhantomStick</title>"
               "<style>body{font-family:system-ui,Arial;background:#111;color:#eee;margin:0;padding:20px}"
               "h1{color:#FF8200}h3{color:#FF8200;margin:18px 0 6px}"
               "a{display:block;padding:12px;margin:8px 0;background:#1d1d1d;"
               "color:#FF8200;text-decoration:none;border-radius:8px}"
               "input{width:100%;box-sizing:border-box;padding:10px;margin:6px 0;border-radius:8px;"
               "border:1px solid #333;background:#1d1d1d;color:#eee}"
               "button{width:100%;padding:12px;border:0;border-radius:8px;background:#FF8200;"
               "color:#111;font-weight:700;font-size:16px}"
               ".i{color:#aaa;font-size:14px}</style></head><body>"
               "<h1>&#128123; PhantomStick</h1><div class=i>");
        h += "Chip " + String(ESP.getChipModel()) + " &middot; Free RAM " +
             String(ESP.getFreeHeap()/1024) + "KB &middot; FS used " +
             String((unsigned)(LittleFS.usedBytes()/1024)) + "KB</div>";

        h += F("<h3>Captures</h3>"
               "<a href='/portal'>Portal captures</a>"
               "<a href='/probes'>Probe requests</a>"
               "<a href='/wardrive'>Wardrive log</a>"
               "<a href='/eapol'>EAPOL / handshakes</a>");

        h += F("<h3>WiFi (for NTP clock)</h3>"
               "<form method=POST action=/save>"
               "<input name=ssid placeholder='WiFi SSID' value='");
        h += settings.wifiSsid;
        h += F("'><input name=pass type=password placeholder='WiFi password'>"
               "<button>Save WiFi</button></form>");

        h += F("<h3>Firmware update (OTA)</h3>"
               "<form method=POST action=/update enctype='multipart/form-data'>"
               "<input type=file name=fw accept='.bin'>"
               "<button>Flash .bin</button></form>"
               "<div class=i>Upload a PhantomStick app .bin to update over the air.</div>"
               "</body></html>");
        return h;
    }

    WebServer   _http{80};
    const char* _ssid = "PhantomStick";
    const char* _pass = "phantom123";
    uint8_t     _clients = 0;
    volatile bool _ota = false;
    bool        _otaShown = false;
};
