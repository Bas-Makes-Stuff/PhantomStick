// =============================================================================
//  NetToolsApp.h  -  Join a real network (saved WiFi creds) then run a
//     quick TCP ping and a common-port scan against the gateway.
//     (No raw ICMP socket on this stack, so "ping" measures a TCP connect's
//     round trip - a close enough proxy for reachability/latency checks.)
// =============================================================================
#pragma once
#include "core/App.h"
#include "ui/UI.h"
#include "core/Settings.h"
#include <WiFi.h>

class NetToolsApp : public App {
public:
    NetToolsApp() { title = "Net Tools"; }

    void onExit() override { if (_connected) disconnect(); }

    App* tick(Btn b) override {
        if (!_connected) {
            switch (b) {
                case Btn::Back:   return BACK;
                case Btn::Select: connect(); markDirty(); return nullptr;
                default: return nullptr;
            }
        }
        switch (b) {
            case Btn::Back:   disconnect(); markDirty(); return nullptr;
            case Btn::Next:   _action = (_action + 1) % 3; markDirty(); return nullptr;
            case Btn::Select:
                if      (_action == 0) pingGateway();
                else if (_action == 1) portScan();
                else                   disconnect();
                markDirty();
                return nullptr;
            default: return nullptr;
        }
    }

    void draw() override {
        const Palette& p = theme();
        UI::header("Net Tools");
        M5.Display.fillRect(0, UI::bodyTop(), SCREEN_W, UI::bodyHeight(), p.bg);
        M5.Display.setFont(&fonts::Font0); M5.Display.setTextSize(1);

        if (!_connected) {
            M5.Display.setTextDatum(middle_center);
            if (!settings.wifiSsid[0]) {
                M5.Display.setTextColor(p.textDim, p.bg);
                M5.Display.drawString("set WiFi in Web UI first", SCREEN_W/2, UI::bodyTop()+30);
            } else {
                char s[40]; snprintf(s, sizeof(s), "join %s", settings.wifiSsid);
                M5.Display.setTextColor(p.text, p.bg);
                M5.Display.drawString(s, SCREEN_W/2, UI::bodyTop()+24);
                M5.Display.setTextColor(p.textDim, p.bg);
                M5.Display.drawString(_msg[0] ? _msg : "press OK to connect",
                                      SCREEN_W/2, UI::bodyTop()+44);
            }
            UI::footer(nullptr, "Connect", "Back");
            return;
        }

        M5.Display.setTextDatum(top_left);
        int y = UI::bodyTop() + 3;
        auto row = [&](const char* k, const String& v) {
            M5.Display.setTextColor(p.textDim, p.bg); M5.Display.drawString(k, 6, y);
            M5.Display.setTextColor(p.text, p.bg);    M5.Display.drawString(v, 50, y);
            y += 12;
        };
        row("IP",   WiFi.localIP().toString());
        row("GW",   WiFi.gatewayIP().toString());
        row("RSSI", String(WiFi.RSSI()) + " dBm");

        static const char* ACTS[3] = {"Ping GW", "Port Scan GW", "Disconnect"};
        M5.Display.setTextColor(p.accent == p.bg ? p.text : p.accent, p.bg);
        char s[28]; snprintf(s, sizeof(s), "[ %s ]", ACTS[_action]);
        M5.Display.drawString(s, 6, y + 2);
        y += 16;

        M5.Display.setTextColor(p.text, p.bg);
        for (int i = 0; i < _resultN && y < UI::bodyBottom() - 8; ++i) {
            M5.Display.drawString(_result[i], 6, y);
            y += 12;
        }
        UI::footer("Action", "Run", "Back");
    }

private:
    void connect() {
        if (!settings.wifiSsid[0]) { strcpy(_msg, "no WiFi set"); return; }
        UI::banner("Net Tools", "connecting...", settings.wifiSsid, theme().accent);
        WiFi.mode(WIFI_STA);
        WiFi.begin(settings.wifiSsid, settings.wifiPass);
        uint32_t t0 = millis();
        while (WiFi.status() != WL_CONNECTED && millis() - t0 < 9000) delay(120);
        if (WiFi.status() == WL_CONNECTED) {
            _connected = true; _resultN = 0; _action = 0;
        } else {
            strcpy(_msg, "connect failed");
            WiFi.disconnect(true); WiFi.mode(WIFI_OFF);
        }
    }

    void disconnect() {
        WiFi.disconnect(true); WiFi.mode(WIFI_OFF);
        _connected = false; _resultN = 0; _msg[0] = 0;
    }

    void pingGateway() {
        _resultN = 0;
        IPAddress gw = WiFi.gatewayIP();
        UI::banner("Ping", gw.toString().c_str());
        for (int i = 0; i < 4 && _resultN < MAXR; ++i) {
            uint32_t t0 = millis();
            WiFiClient c;
            bool ok = c.connect(gw, 80, 700);
            uint32_t dt = millis() - t0;
            c.stop();
            char line[24];
            if (ok) snprintf(line, sizeof(line), "seq%d: %lums", i+1, (unsigned long)dt);
            else    snprintf(line, sizeof(line), "seq%d: timeout", i+1);
            strncpy(_result[_resultN++], line, sizeof(_result[0])-1);
        }
    }

    void portScan() {
        _resultN = 0;
        IPAddress gw = WiFi.gatewayIP();
        static const uint16_t ports[] = {21,22,23,25,53,80,110,143,443,445,3389,8080};
        UI::banner("Port Scan", gw.toString().c_str());
        for (size_t i = 0; i < sizeof(ports)/sizeof(*ports) && _resultN < MAXR; ++i) {
            WiFiClient c;
            bool open = c.connect(gw, ports[i], 250);
            c.stop();
            char line[20];
            snprintf(line, sizeof(line), "%5u: %s", ports[i], open ? "OPEN" : "closed");
            strncpy(_result[_resultN++], line, sizeof(_result[0])-1);
        }
    }

    static constexpr int MAXR = 12;
    bool _connected = false;
    int  _action = 0;
    char _msg[20] = "";
    char _result[MAXR][24];
    int  _resultN = 0;
};
