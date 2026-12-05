// =============================================================================
//  WebUIApp.h  -  Starts an AP + web server to:
//                 - view device info
//                 - browse / download captured logs, PMKID hashes, PCAP
//                 - set the WiFi creds used for NTP sync / Net Tools
//                 - export / import settings as JSON (PIN + WiFi password
//                   are never exported, for safety)
//                 - OTA firmware update (upload a new .bin from your phone)
// =============================================================================
#pragma once
#include "core/App.h"
#include "ui/UI.h"
#include "core/Settings.h"
#include "ui/Theme.h"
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
        serveFile("/pmkid",    "/pmkid.log");

        _http.on("/capture.pcap", HTTP_GET, [this]() {
            File f = LittleFS.open("/capture.pcap", FILE_READ);
            if (!f) { _http.send(404, "text/plain", "no capture yet"); return; }
            _http.sendHeader("Content-Disposition", "attachment; filename=capture.pcap");
            _http.streamFile(f, "application/vnd.tcpdump.pcap");
            f.close();
        });
        _http.on("/capture/clear", HTTP_POST, [this]() {
            LittleFS.remove("/capture.pcap");
            _http.send(200, "text/html", "<meta http-equiv=refresh content='1;url=/'>Cleared.");
        });

        // --- custom Evil Portal page -------------------------------------------
        _http.on("/portal/upload", HTTP_POST,
            [this]() {
                _http.send(200, "text/html",
                           "<meta http-equiv=refresh content='1;url=/'>Portal saved.");
            },
            [this]() {
                HTTPUpload& up = _http.upload();
                if (up.status == UPLOAD_FILE_START) {
                    _portalFile = LittleFS.open("/portal_custom.html", FILE_WRITE);
                } else if (up.status == UPLOAD_FILE_WRITE) {
                    if (_portalFile) _portalFile.write(up.buf, up.currentSize);
                } else if (up.status == UPLOAD_FILE_END) {
                    if (_portalFile) _portalFile.close();
                }
            });
        _http.on("/portal/clear", HTTP_POST, [this]() {
            LittleFS.remove("/portal_custom.html");
            _http.send(200, "text/html", "<meta http-equiv=refresh content='1;url=/'>Cleared.");
        });

        // --- WiFi creds (for NTP / Net Tools) ---------------------------------
        _http.on("/save", HTTP_POST, [this]() {
            settings.saveWifi(_http.arg("ssid").c_str(), _http.arg("pass").c_str());
            _http.send(200, "text/html",
                       "<meta http-equiv=refresh content='1;url=/'>Saved.");
        });

        // --- settings export / import -----------------------------------------
        _http.on("/settings.json", HTTP_GET, [this]() {
            _http.send(200, "application/json", exportJson());
        });
        _http.on("/settings/import", HTTP_POST,
            [this]() {
                applyImport(_importBuf);
                _importBuf = "";
                _http.send(200, "text/html",
                           "<meta http-equiv=refresh content='1;url=/'>Imported.");
            },
            [this]() {
                HTTPUpload& up = _http.upload();
                if (up.status == UPLOAD_FILE_START) _importBuf = "";
                else if (up.status == UPLOAD_FILE_WRITE) {
                    for (size_t i = 0; i < up.currentSize && _importBuf.length() < 4096; ++i)
                        _importBuf += (char)up.buf[i];
                }
            });

        // --- OTA firmware update -----------------------------------------------
        _http.on("/update", HTTP_POST,
            [this]() {
                _http.sendHeader("Connection", "close");
                _http.send(200, "text/html", Update.hasError()
                           ? "<h2>Update FAILED</h2>"
                           : "<h2>OK - rebooting...</h2>");
                delay(600);
                ESP.restart();
            },
            [this]() {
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

    static String jsonEsc(const char* s) {
        String o;
        for (const char* p = s; *p; ++p) {
            if (*p == '"' || *p == '\\') o += '\\';
            o += *p;
        }
        return o;
    }

    String exportJson() {
        String j = "{";
        j += "\"brightness\":" + String(settings.brightness) + ",";
        j += "\"theme\":" + String(settings.theme) + ",";
        j += "\"sound\":" + String(settings.sound ? "true" : "false") + ",";
        j += "\"dimSec\":" + String(settings.dimSec) + ",";
        j += "\"tzMin\":" + String(settings.tzMin) + ",";
        j += "\"wifiSsid\":\"" + jsonEsc(settings.wifiSsid) + "\",";
        j += "\"favorites\":\"" + jsonEsc(settings.favorites) + "\",";
        j += "\"pinEnabled\":" + String(settings.pinEnabled ? "true" : "false");
        j += "}";
        return j;
    }

    static long jsonInt(const String& body, const char* key, long def) {
        String pat = String("\"") + key + "\":";
        int i = body.indexOf(pat);
        if (i < 0) return def;
        return body.substring(i + pat.length()).toInt();
    }
    static bool jsonBool(const String& body, const char* key, bool def) {
        String pat = String("\"") + key + "\":";
        int i = body.indexOf(pat);
        if (i < 0) return def;
        return body.substring(i + pat.length(), i + pat.length() + 4) == "true";
    }
    static String jsonStr(const String& body, const char* key, const String& def) {
        String pat = String("\"") + key + "\":\"";
        int i = body.indexOf(pat);
        if (i < 0) return def;
        i += pat.length();
        int j = body.indexOf('"', i);
        if (j < 0) return def;
        return body.substring(i, j);
    }

    void applyImport(const String& body) {
        if (!body.length()) return;
        settings.brightness = (uint8_t)jsonInt(body, "brightness", settings.brightness);
        settings.theme      = (uint8_t)(jsonInt(body, "theme", settings.theme) % THEME_COUNT);
        settings.sound      = jsonBool(body, "sound", settings.sound);
        settings.dimSec     = (uint16_t)jsonInt(body, "dimSec", settings.dimSec);
        settings.tzMin      = (int16_t)jsonInt(body, "tzMin", settings.tzMin);
        settings.save();
        settings.saveTz();
        M5.Display.setBrightness(settings.brightness);

        String ssid = jsonStr(body, "wifiSsid", "");
        if (ssid.length()) settings.saveWifi(ssid.c_str(), settings.wifiPass);

        String favs = jsonStr(body, "favorites", "");
        if (favs.length()) settings.importFavorites(favs.c_str());
    }

    String index() {
        String h; h.reserve(2200);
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
               "<a href='/eapol'>EAPOL / handshakes</a>"
               "<a href='/pmkid'>PMKID hashes (hashcat -m 16800)</a>"
               "<a href='/capture.pcap'>Download capture.pcap</a>");
        h += F("<form method=POST action=/capture/clear>"
               "<button style='background:#333;color:#eee'>Clear PCAP</button></form>");

        h += F("<h3>WiFi (for NTP clock / Net Tools)</h3>"
               "<form method=POST action=/save>"
               "<input name=ssid placeholder='WiFi SSID' value='");
        h += settings.wifiSsid;
        h += F("'><input name=pass type=password placeholder='WiFi password'>"
               "<button>Save WiFi</button></form>");

        h += F("<h3>Custom Evil Portal page</h3>"
               "<form method=POST action=/portal/upload enctype='multipart/form-data'>"
               "<input type=file name=html accept='.html,.htm'>"
               "<button>Upload custom page</button></form>"
               "<form method=POST action=/portal/clear>"
               "<button style='background:#333;color:#eee'>Clear custom page</button></form>"
               "<div class=i>Needs a &lt;form action='/login' method='post'&gt; with "
               "email/password fields. Select it as the \"Custom\" template on-device.</div>");

        h += F("<h3>Settings backup</h3>"
               "<a href='/settings.json'>Export settings.json</a>"
               "<form method=POST action=/settings/import enctype='multipart/form-data'>"
               "<input type=file name=cfg accept='.json'>"
               "<button>Import settings.json</button></form>"
               "<div class=i>PIN and WiFi password are never exported.</div>");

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
    String      _importBuf;
    File        _portalFile;
};
