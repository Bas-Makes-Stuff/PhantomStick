// =============================================================================
//  PhantomStick  -  main entry point
//  ---------------------------------------------------------------------------
//  A Flipper-style multi-tool firmware for the M5StickC Plus2.
//  Menu grammar, status bar and controls mirror the Flipper Zero; artwork is
//  original. Features: WiFi scan/beacon/deauth/sniffer/portal/PMKID/PCAP,
//  BLE spam/scan/beacon, IR TV-B-Gone, settings, themes, PIN lock, favorites,
//  a Serial CLI, and device info.
//
//  Controls:  BtnB = Down/Next   BtnB(hold) = Favorite
//             BtnA = OK/Select   BtnA(hold) = Up/Alt
//             PWR  = Back
// =============================================================================
#include <M5Unified.h>
#include "config.h"
#include "core/Settings.h"
#include "core/Storage.h"
#include "core/Input.h"
#include "core/AppManager.h"
#include "core/SerialCli.h"
#include "ui/MenuApp.h"
#include "apps/DesktopApp.h"
#include "apps/system/LogViewerApp.h"
#include "apps/system/PinEntryApp.h"

#include "apps/wifi/WifiScanApp.h"
#include "apps/wifi/BeaconSpamApp.h"
#include "apps/wifi/DeauthApp.h"
#include "apps/wifi/SnifferApp.h"
#include "apps/wifi/EvilPortalApp.h"
#include "apps/wifi/DeauthDetectorApp.h"
#include "apps/wifi/WardriveApp.h"
#include "apps/wifi/ProbeSnifferApp.h"
#include "apps/wifi/HandshakeApp.h"
#include "apps/wifi/StationScanApp.h"
#include "apps/wifi/KarmaApp.h"
#include "apps/wifi/PwnagotchiApp.h"
#include "apps/wifi/PmkidApp.h"
#include "apps/wifi/PcapCaptureApp.h"
#include "apps/wifi/ChannelAnalyzerApp.h"
#include "apps/ble/BleSpamApp.h"
#include "apps/ble/BleScanApp.h"
#include "apps/ble/BadBleApp.h"
#include "apps/ble/AirTagScanApp.h"
#include "apps/ble/BleBeaconApp.h"
#include "apps/ir/TVBGoneApp.h"
#include "apps/ir/IRRemoteApp.h"
#include "apps/tools/FlashlightApp.h"
#include "apps/tools/LevelApp.h"
#include "apps/tools/ClockApp.h"
#include "apps/tools/QRCodeApp.h"
#include "apps/tools/I2CScanApp.h"
#include "apps/tools/PowerApp.h"
#include "apps/tools/WebUIApp.h"
#include "apps/tools/NetToolsApp.h"
#include "apps/games/SnakeApp.h"
#include "apps/games/BreakoutApp.h"
#include "apps/games/DinoApp.h"
#include "apps/system/SystemInfoApp.h"
#include "apps/system/SettingsApp.h"
#include "apps/system/HelpApp.h"
#include "apps/system/AboutApp.h"

// Global persistent settings (declared extern in Settings.h).
Settings   settings;
AppManager appMgr;

// Sentinel returned by App::tick() to request "pop this screen".
App* const App::BACK = reinterpret_cast<App*>(0x1);

// ---- feature registry: one source of truth for every leaf app, so the
//      category menus AND the Favorites menu stay in sync automatically ----
enum Cat { WIFI, BLE, IR, TOOLS, GAMES };
struct RegEntry {
    Cat             cat;
    const char*     key;
    const char*     label;
    Ico             icon;
    MenuApp::Factory make;
};

static const RegEntry REGISTRY[] = {
    {WIFI, "wifi.scan",      "Scan APs",    Ico::Wifi,  []{ return new WifiScanApp();        }},
    {WIFI, "wifi.beacon",    "Beacon Spam", Ico::Radio, []{ return new BeaconSpamApp();      }},
    {WIFI, "wifi.deauth",    "Deauth",      Ico::Skull, []{ return new DeauthApp();          }},
    {WIFI, "wifi.deauthmon", "Deauth Mon",  Ico::Radio, []{ return new DeauthDetectorApp();  }},
    {WIFI, "wifi.sniffer",   "Sniffer",     Ico::Wifi,  []{ return new SnifferApp();         }},
    {WIFI, "wifi.chan",      "Chan. Analyzer", Ico::Radio, []{ return new ChannelAnalyzerApp(); }},
    {WIFI, "wifi.probe",     "Probe Sniff", Ico::Wifi,  []{ return new ProbeSnifferApp();    }},
    {WIFI, "wifi.stations",  "Stations",    Ico::Wifi,  []{ return new StationScanApp();     }},
    {WIFI, "wifi.wardrive",  "Wardrive",    Ico::Radio, []{ return new WardriveApp();        }},
    {WIFI, "wifi.handshake", "Handshake",   Ico::Skull, []{ return new HandshakeApp();       }},
    {WIFI, "wifi.pmkid",     "PMKID",       Ico::Skull, []{ return new PmkidApp();           }},
    {WIFI, "wifi.pcap",      "PCAP Capture",Ico::Radio, []{ return new PcapCaptureApp();     }},
    {WIFI, "wifi.karma",     "Karma",       Ico::Skull, []{ return new KarmaApp();           }},
    {WIFI, "wifi.pwn",       "Pwn Mode",    Ico::Skull, []{ return new PwnagotchiApp();      }},
    {WIFI, "wifi.portal",    "Evil Portal", Ico::Skull, []{ return new EvilPortalApp();      }},

    {BLE, "ble.spam",    "BLE Spam",     Ico::Skull,     []{ return new BleSpamApp();    }},
    {BLE, "ble.scan",    "BLE Scan",     Ico::Bluetooth, []{ return new BleScanApp();    }},
    {BLE, "ble.tracker", "Tracker Scan", Ico::Bluetooth, []{ return new AirTagScanApp(); }},
    {BLE, "ble.beacon",  "BLE Beacon",   Ico::Bluetooth, []{ return new BleBeaconApp();  }},
    {BLE, "ble.badble",  "BadBLE",       Ico::Skull,     []{ return new BadBleApp();     }},

    {IR, "ir.tvbgone", "TV-B-Gone", Ico::IR, []{ return new TVBGoneApp(); }},
    {IR, "ir.remote",  "IR Remote", Ico::IR, []{ return new IRRemoteApp();}},

    {TOOLS, "tools.flashlight","Flashlight",Ico::Light,  []{ return new FlashlightApp(); }},
    {TOOLS, "tools.level",     "Level",     Ico::Level,  []{ return new LevelApp();      }},
    {TOOLS, "tools.clock",     "Clock",     Ico::Clock,  []{ return new ClockApp();      }},
    {TOOLS, "tools.qr",        "QR Code",   Ico::Info,   []{ return new QRCodeApp();     }},
    {TOOLS, "tools.i2c",       "I2C Scan",  Ico::System, []{ return new I2CScanApp();    }},
    {TOOLS, "tools.net",       "Net Tools", Ico::Wifi,   []{ return new NetToolsApp();   }},
    {TOOLS, "tools.webui",     "Web UI",    Ico::Wifi,   []{ return new WebUIApp();      }},
    {TOOLS, "tools.power",     "Power",     Ico::System, []{ return new PowerApp();      }},

    {GAMES, "games.snake",    "Snake",    Ico::Games, []{ return new SnakeApp();    }},
    {GAMES, "games.breakout", "Breakout", Ico::Games, []{ return new BreakoutApp(); }},
    {GAMES, "games.dino",     "Dino Run", Ico::Games, []{ return new DinoApp();     }},
};
static constexpr int REGISTRY_N = (int)(sizeof(REGISTRY) / sizeof(REGISTRY[0]));

static MenuApp* fillFromCategory(MenuApp* m, Cat c) {
    for (int i = 0; i < REGISTRY_N; ++i)
        if (REGISTRY[i].cat == c) m->add(REGISTRY[i].label, REGISTRY[i].icon, REGISTRY[i].make, REGISTRY[i].key);
    return m;
}

// ---- menu tree --------------------------------------------------------------
static App* makeWifiMenu() {
    auto* m = fillFromCategory(new MenuApp("WiFi"), WIFI);
    m->add("Portal Logs", Ico::Info, []{ return new LogViewerApp("Portal Log", "/portal.log"); });
    m->add("Wardrive Log",Ico::Info, []{ return new LogViewerApp("Wardrive", "/wardrive.log"); });
    m->add("Probe Log",   Ico::Info, []{ return new LogViewerApp("Probes", "/probes.log"); });
    m->add("EAPOL Log",   Ico::Info, []{ return new LogViewerApp("EAPOL", "/eapol.log"); });
    m->add("PMKID Log",   Ico::Info, []{ return new LogViewerApp("PMKID", "/pmkid.log"); });
    return m;
}
static App* makeBleMenu()   { return fillFromCategory(new MenuApp("Bluetooth"), BLE); }
static App* makeIrMenu()    { return fillFromCategory(new MenuApp("Infrared"),  IR); }
static App* makeToolsMenu() { return fillFromCategory(new MenuApp("Tools"),     TOOLS); }
static App* makeGamesMenu() { return fillFromCategory(new MenuApp("Games"),     GAMES); }

static App* makeFavoritesMenu() {
    auto* m = new MenuApp("Favorites");
    for (int i = 0; i < REGISTRY_N; ++i)
        if (settings.isFavorite(REGISTRY[i].key))
            m->add(REGISTRY[i].label, REGISTRY[i].icon, REGISTRY[i].make, REGISTRY[i].key);
    return m;
}

static App* makeMainMenu() {
    auto* m = new MenuApp(FW_NAME);
    m->add("Favorites",   Ico::Star,      makeFavoritesMenu);
    m->add("WiFi",        Ico::Wifi,      makeWifiMenu);
    m->add("Bluetooth",   Ico::Bluetooth, makeBleMenu);
    m->add("Infrared",    Ico::IR,        makeIrMenu);
    m->add("Tools",       Ico::Tools,     makeToolsMenu);
    m->add("Games",       Ico::Games,     makeGamesMenu);
    m->add("Settings",    Ico::Settings,  []{ return new SettingsApp();   });
    m->add("Device Info", Ico::System,    []{ return new SystemInfoApp(); });
    m->add("Controls",    Ico::Info,      []{ return new HelpApp();       });
    m->add("About",       Ico::Info,      []{ return new AboutApp();      });
    return m;
}

// ---- Arduino entry points ---------------------------------------------------
void setup() {
    auto cfg = M5.config();
    M5.begin(cfg);
    M5.Display.setRotation(SCREEN_ROTATION);
    M5.Display.setFont(&fonts::Font0);

    settings.begin();
    Storage::begin();
    M5.Display.setBrightness(settings.brightness);
    M5.Speaker.begin();
    M5.Speaker.setVolume(140);
    Input::begin();
    SerialCli::begin();

    // splash: name + big mascot + version
    {
        const Palette& p = theme();
        UI::clear();
        M5.Display.setTextDatum(middle_center);
        M5.Display.setTextSize(1);
        M5.Display.setFont(&fonts::FreeSansBold12pt7b);
        M5.Display.setTextColor(p.text, p.bg);
        M5.Display.drawString(FW_NAME, SCREEN_W/2, 22);
        Icons::mascot(SCREEN_W/2, SCREEN_H - 24, p.text, p.bg, false, 1.3f);
        M5.Display.setFont(&fonts::Font0);
        M5.Display.setTextColor(p.textDim, p.bg);
        M5.Display.drawString("v" FW_VERSION, SCREEN_W/2, SCREEN_H - 9);
        if (settings.sound) { M5.Speaker.tone(1800,80); delay(90);
                              M5.Speaker.tone(2600,120); }
        delay(650);
    }

    if (settings.pinEnabled && settings.pin[0]) {
        appMgr.push(new PinEntryApp(PinEntryApp::VERIFY,
                                    []{ return new DesktopApp(makeMainMenu); }));
    } else {
        appMgr.push(new DesktopApp(makeMainMenu));
    }
}

void loop() {
    appMgr.loop();
    SerialCli::poll();
    delay(1);   // minimal yield: feeds the watchdog, keeps attack loops fast
}
