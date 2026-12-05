// =============================================================================
//  PhantomStick  -  main entry point
//  ---------------------------------------------------------------------------
//  A Flipper-style multi-tool firmware for the M5StickC Plus2.
//  Menu grammar, status bar and controls mirror the Flipper Zero; artwork is
//  original. Features: WiFi scan/beacon/deauth/sniffer/portal, BLE spam/scan,
//  IR TV-B-Gone, settings, themes and device info.
//
//  Controls:  BtnB = Down/Next   BtnA = OK/Select   BtnA(hold) = Up/Alt
//             PWR  = Back
// =============================================================================
#include <M5Unified.h>
#include "config.h"
#include "core/Settings.h"
#include "core/Storage.h"
#include "core/Input.h"
#include "core/AppManager.h"
#include "ui/MenuApp.h"
#include "apps/DesktopApp.h"
#include "apps/system/LogViewerApp.h"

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
#include "apps/games/SnakeApp.h"
#include "apps/system/SystemInfoApp.h"
#include "apps/system/SettingsApp.h"
#include "apps/system/HelpApp.h"
#include "apps/system/AboutApp.h"

// Global persistent settings (declared extern in Settings.h).
Settings   settings;
AppManager appMgr;

// Sentinel returned by App::tick() to request "pop this screen".
App* const App::BACK = reinterpret_cast<App*>(0x1);

// ---- menu tree --------------------------------------------------------------
static App* makeWifiMenu() {
    auto* m = new MenuApp("WiFi");
    m->add("Scan APs",    Ico::Wifi,  []{ return new WifiScanApp();  });
    m->add("Beacon Spam", Ico::Radio, []{ return new BeaconSpamApp();});
    m->add("Deauth",      Ico::Skull, []{ return new DeauthApp();    });
    m->add("Deauth Mon",  Ico::Radio, []{ return new DeauthDetectorApp(); });
    m->add("Sniffer",     Ico::Wifi,  []{ return new SnifferApp();   });
    m->add("Probe Sniff", Ico::Wifi,  []{ return new ProbeSnifferApp(); });
    m->add("Stations",    Ico::Wifi,  []{ return new StationScanApp(); });
    m->add("Wardrive",    Ico::Radio, []{ return new WardriveApp();  });
    m->add("Handshake",   Ico::Skull, []{ return new HandshakeApp(); });
    m->add("Karma",       Ico::Skull, []{ return new KarmaApp();     });
    m->add("Pwn Mode",    Ico::Skull, []{ return new PwnagotchiApp();});
    m->add("Evil Portal", Ico::Skull, []{ return new EvilPortalApp();});
    m->add("Portal Logs", Ico::Info,  []{ return new LogViewerApp("Portal Log", "/portal.log"); });
    m->add("Wardrive Log",Ico::Info,  []{ return new LogViewerApp("Wardrive", "/wardrive.log"); });
    m->add("Probe Log",   Ico::Info,  []{ return new LogViewerApp("Probes", "/probes.log"); });
    m->add("EAPOL Log",   Ico::Info,  []{ return new LogViewerApp("EAPOL", "/eapol.log"); });
    return m;
}

static App* makeBleMenu() {
    auto* m = new MenuApp("Bluetooth");
    m->add("BLE Spam", Ico::Skull,     []{ return new BleSpamApp(); });
    m->add("BLE Scan", Ico::Bluetooth, []{ return new BleScanApp(); });
    m->add("Tracker Scan", Ico::Bluetooth, []{ return new AirTagScanApp(); });
    m->add("BLE Beacon", Ico::Bluetooth, []{ return new BleBeaconApp(); });
    m->add("BadBLE",   Ico::Skull,     []{ return new BadBleApp();  });
    return m;
}

static App* makeIrMenu() {
    auto* m = new MenuApp("Infrared");
    m->add("TV-B-Gone",  Ico::IR, []{ return new TVBGoneApp();  });
    m->add("IR Remote",  Ico::IR, []{ return new IRRemoteApp(); });
    return m;
}

static App* makeToolsMenu() {
    auto* m = new MenuApp("Tools");
    m->add("Flashlight", Ico::Light,  []{ return new FlashlightApp(); });
    m->add("Level",      Ico::Level,  []{ return new LevelApp();      });
    m->add("Clock",      Ico::Clock,  []{ return new ClockApp();      });
    m->add("QR Code",    Ico::Info,   []{ return new QRCodeApp();     });
    m->add("I2C Scan",   Ico::System, []{ return new I2CScanApp();    });
    m->add("Web UI",     Ico::Wifi,   []{ return new WebUIApp();      });
    m->add("Power",      Ico::System, []{ return new PowerApp();      });
    return m;
}

static App* makeGamesMenu() {
    auto* m = new MenuApp("Games");
    m->add("Snake", Ico::Games, []{ return new SnakeApp(); });
    return m;
}

static App* makeMainMenu() {
    auto* m = new MenuApp(FW_NAME);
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

    // splash: mascot + name
    {
        const Palette& p = theme();
        UI::clear();
        Icons::mascot(SCREEN_W/2, SCREEN_H/2 + 6, p.text, p.bg, false);
        M5.Display.setFont(&fonts::Font0);
        M5.Display.setTextDatum(middle_center);
        M5.Display.setTextColor(p.text, p.bg);
        M5.Display.setTextSize(2);
        M5.Display.drawString(FW_NAME, SCREEN_W/2, 26);
        M5.Display.setTextSize(1);
        M5.Display.setTextColor(p.textDim, p.bg);
        M5.Display.drawString("v" FW_VERSION, SCREEN_W/2, SCREEN_H - 14);
        if (settings.sound) { M5.Speaker.tone(1800,80); delay(90);
                              M5.Speaker.tone(2600,120); }
        delay(900);
    }

    appMgr.push(new DesktopApp(makeMainMenu));
}

void loop() {
    appMgr.loop();
    delay(1);   // minimal yield: feeds the watchdog, keeps attack loops fast
}
