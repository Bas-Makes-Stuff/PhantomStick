// =============================================================================
//  WifiCommon.h  -  Shared WiFi state, raw-frame TX, and scan results.
// =============================================================================
#pragma once
#include <Arduino.h>
#include "config.h"

struct ApInfo {
    char     ssid[33];
    uint8_t  bssid[6];
    int32_t  rssi;
    uint8_t  channel;
    uint8_t  enc;        // wifi_auth_mode_t
};

namespace WifiCtl {
    // Scan for access points. Returns count stored in `out` (max MAX_SCAN_RESULTS).
    int scan(ApInfo* out, int maxN, uint32_t perChannelMs = 0);

    // Bring the radio up in raw-injection mode on `channel`.
    void beginRaw(uint8_t channel);

    // Change the active channel (for hopping / per-target attacks).
    void setChannel(uint8_t channel);

    // Transmit a raw 802.11 frame. Returns true on success.
    bool send(const uint8_t* frame, int len);

    // Tear the radio down.
    void stop();

    // True while beginRaw() is active and not yet stop()'d. Lets background
    // helpers (Serial CLI) avoid clashing with whatever app is driving radio.
    bool isActive();

    // --- frame builders (write into `buf`, return length) ---
    int buildBeacon(uint8_t* buf, const char* ssid, const uint8_t* srcMac,
                    uint8_t channel);
    int buildDeauth(uint8_t* buf, const uint8_t* ap, const uint8_t* station,
                    uint8_t reason = 7);

    const char* encName(uint8_t enc);
}
