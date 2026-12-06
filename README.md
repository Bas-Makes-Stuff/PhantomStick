<div align="center">

# 👻 PhantomStick

**A Flipper-Zero–style multi-tool firmware for the M5StickC Plus2**

Monochrome orange UI · icon menus · idle mascot · WiFi / BLE / IR tooling

![platform](https://img.shields.io/badge/platform-ESP32--PICO-orange)
![board](https://img.shields.io/badge/board-M5StickC%20Plus2-orange)
![framework](https://img.shields.io/badge/framework-Arduino%20%2F%20PlatformIO-blue)
![license](https://img.shields.io/badge/license-MIT-green)

<img src="docs/desktop.svg" width="420" alt="PhantomStick idle screen">

</div>

> ⚠️ **For research and authorised testing only.**
> Transmitting deauthentication/beacon frames, running rogue access points, or
> flooding BLE advertisements can be **illegal** when used against networks,
> devices or people without explicit permission. Only ever point these tools at
> hardware **you own** or are **explicitly authorised to test**. You are solely
> responsible for how you use this firmware.

---

## 📸 The UI

<div align="center">
<table>
<tr>
<td align="center"><img src="docs/menu.svg" width="330"><br><sub>Main menu — icon rows, inverted selection</sub></td>
<td align="center"><img src="docs/ble_spam.svg" width="330"><br><sub>BLE Spam — "Sour Apple" &amp; friends</sub></td>
</tr>
<tr>
<td align="center"><img src="docs/wifi_scan.svg" width="330"><br><sub>WiFi scanner with live list</sub></td>
<td align="center"><img src="docs/desktop.svg" width="330"><br><sub>Idle desktop + phantom mascot</sub></td>
</tr>
</table>
</div>

---

## ✨ Features

### 📡 WiFi
- **AP Scanner** — SSID / BSSID / channel / RSSI / security, sorted by signal, with a detail view
- **Beacon Spam** — flood fake SSIDs (random / funny / rickroll / **clone nearby APs**), channel-hopping
- **Deauth** — target one AP from a live scan, or **ATTACK ALL** across channels
- **Deauth Monitor** — passively detect deauth/disassoc floods in the air
- **Sniffer** — promiscuous packet monitor, mgmt/data/ctrl split, live bar graph, channel hop/lock
- **Probe Sniffer** — capture the SSIDs phones nearby are searching for (logged)
- **Station Scan** — list nearby client devices by MAC + RSSI
- **Handshake / EAPOL** — detect WPA 4-way handshakes and log AP BSSIDs
- **PMKID capture** — pulls the PMKID straight out of EAPOL message 1 (no client needed), exports `hashcat -m 16800`-ready lines
- **PCAP Capture** — raw 802.11 frames to a real `.pcap`, download it from the Web UI and open in Wireshark
- **Channel Analyzer** — live 1–13 histogram of packet rate or average RSSI per channel
- **Karma** — capture the SSIDs phones are probing for, then press OK to launch a **real open AP** under that exact name + the Evil Portal login, straight away
- **Pwn Mode** — autonomous pwnagotchi-style hunt: channel-hop, auto-deauth, harvest handshakes, feed the pet XP (hands-free)
- **Deauth** — target one AP, **ATTACK ALL**, or harvest that AP's live clients and hit **one specific device**
- **Wardrive** — continuously log unique APs to flash
- **Evil Portal / Evil Twin** — SoftAP + captive DNS + fake login (Generic/Google/Apple/Microsoft, or a **Custom** page you upload via the Web UI), **clone any scanned SSID**, captures saved to flash
- **Log viewers** — browse Portal / Wardrive / Probe / EAPOL / PMKID logs on-device

### 🔵 Bluetooth (BLE)
- **BLE Spam** — fast payload rotation with **per-advert MAC randomization**:
  - **Apple (Sour Apple)** — AirPods / setup / Apple-TV pop-ups
  - **Samsung** · **Google Fast Pair** · **Windows SwiftPair** · **All**
- **BLE Scanner** — nearby advertisers with name + RSSI
- **Tracker Scan** — detect AirTag / Find My / Tile / Samsung SmartTag nearby
- **BLE Beacon** — broadcast a steady **iBeacon** or **Eddystone** (URL / UID) beacon
- **BadBLE** — BLE HID keyboard that runs Rubber-Ducky-style payloads

### 🔴 Infrared
- **TV-B-Gone** — sweeps a 40+ code worldwide power database (NEC / Samsung / Sony / Panasonic / Philips RC5–RC6 / JVC) over the onboard IR LED
- **Universal Remote** — brand select (Samsung/LG/Sony/NEC) + power/volume/channel/mute

### 🧰 Tools
- **Flashlight** · **IMU Bubble Level** · **Clock** (RTC, settable, **NTP sync** + timezone)
- **QR Code** generator · **I2C Scanner** (Grove) · **Power** (off/restart/sleep)
- **Net Tools** — join a real network with saved creds, then **TCP ping** and **port-scan** the gateway
- **Web UI** — logs, WiFi config, OTA update, and settings export/import (see below)

### 💻 Serial CLI
Plug in over USB (115200 baud) and type `help` for a Marauder-style command
line: `scan`, `beacon start|stop`, `deauth <bssid|all> [sec]`, `blespam
start|stop`, `status`, `ls` / `cat` / `rm` on captured logs, `xp add <n>`,
`theme <0-3>`, `restart` — works alongside the on-device UI.

### 🔒 Security & quick-launch
- **PIN Lock** — require a 4-digit code at boot (Settings → PIN Lock)
- **Auto-dim** — configurable idle timeout that dims the backlight, restored on any input
- **Favorites** — hold **BtnB** on any app in a menu to star it; starred apps show up in the new **Favorites** menu on the home screen

### 🎮 Games
- **Snake** (two-button control, speeds up)
- **Breakout** — brick breaker with angle-off-the-paddle physics
- **Dino Run** — one-button endless runner, speeds up as you survive

### 🐾 Phantom Pet
- An XP/leveling mascot on the home screen that grows as you use the firmware

### 🌐 Web UI
- Starts an AP; browse device info and **download all captured logs**, PMKID hashes, and the PCAP capture
- Set the **WiFi credentials** used for NTP clock sync / Net Tools
- **Settings export/import** — back up/restore as JSON (PIN and WiFi password are never exported)
- **OTA update** — upload a new firmware `.bin` from your phone, no cable needed

### ⚙️ System
- **Settings** — 4 themes, brightness, UI sound (saved to flash)
- **Device Info** · **Controls** help · **About**

### 🎨 Themes
`Flipper` (authentic orange) · `Flipper Dark` (orange-on-black) · `Phantom` (green) · `Ice` (cyan)

### 🔌 Add-on ready (Grove)
Code structure is ready to extend with **CC1101** (Sub-GHz), **PN532** (NFC/RFID) and **GPS** modules.

---

## 🕹️ Controls

Two face buttons + the power button, Flipper-style:

| Button | Action |
|--------|--------|
| **BtnB** (side)   | Down / Next / cycle option |
| **BtnB** (hold)   | Toggle favorite (quick-launch) |
| **BtnA** (front)  | OK / Select / start–stop |
| **BtnA** (hold)   | Up / secondary action |
| **PWR** (short)   | Back |

---

## 🔧 Flash a prebuilt release (no toolchain needed)

Grab the binaries from the [latest release](https://github.com/Bas-Makes-Stuff/PhantomStick/releases/latest).

**Works great with 🔥 [M5BurnerBuddy](https://github.com/Bas-Makes-Stuff/M5BurnerBuddy)** — a clean,
modern firmware burner for M5Stack devices on Windows. Just point it at
`PhantomStick-factory-v*.bin` and burn over USB — done.

Or with esptool:

```bash
esptool.py --chip esp32 --baud 1500000 write_flash 0x0 PhantomStick-factory-v2.2.0.bin
```

## 🔧 Build from source

Requires [PlatformIO](https://platformio.org/).

```bash
pio run                 # build
pio run -t upload       # flash the connected stick
pio device monitor      # serial log @ 115200
```

The repo ships a custom 8 MB board definition in `boards/` (the stock platform
only includes the 4 MB M5Stick-C). WiFi frame injection is enabled via the
`-zmuldefs` link flag + an `ieee80211_raw_frame_sanity_check` override.

---

## 📁 Project layout

```
src/
  main.cpp            entry point + menu tree
  config.h            pins & tunables
  core/               Input · Settings · App base · AppManager
  ui/                 Theme · Icons + mascot · UI helpers · MenuApp
  apps/
    DesktopApp.h      idle mascot screen (root)
    wifi/             scan · beacon · deauth · sniffer · evil portal
    ble/              spam (Sour Apple…) · scan
    ir/               TV-B-Gone
    system/           settings · device info · about
boards/               custom M5StickC Plus2 (8 MB) board definition
docs/                 UI mockups
```

---

## 🙏 Inspiration

Built in the spirit of the great open ESP32 multi-tools —
[ESP32 Marauder](https://github.com/justcallmekoko/ESP32Marauder),
[Bruce](https://bruce.computer) and
[CatHack](https://github.com/Stachugit/CatHack) — with an original UI, icons and
the little phantom mascot.

## 📜 License

[MIT](LICENSE) © 2026 Bas-Makes-Stuff
