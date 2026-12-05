// =============================================================================
//  config.h  -  Hardware pins, build constants and global tunables
// =============================================================================
#pragma once
#include <Arduino.h>

#define FW_NAME     "PhantomStick"
#define FW_VERSION  "2.1.1"

// ---- Display (M5GFX handles the ST7789, this is just our logical size) ------
// We run the StickC Plus2 in landscape: 240 x 135.
static constexpr int SCREEN_W = 240;
static constexpr int SCREEN_H = 135;
static constexpr uint8_t SCREEN_ROTATION = 3;   // 1 or 3 (USB left/right)

// ---- Onboard peripherals ----------------------------------------------------
// Internal IR LED on the M5StickC Plus2. If IR output does nothing, try 9.
#define IR_TX_PIN        19
// Onboard buzzer / speaker is driven through M5Unified (M5.Speaker).

// ---- Behaviour tunables -----------------------------------------------------
static constexpr uint32_t UI_LONG_PRESS_MS   = 450;   // hold = "back"
static constexpr uint32_t SCAN_DEFAULT_MS    = 4000;  // wifi/ble scan window
static constexpr uint8_t  DEFAULT_BRIGHTNESS = 110;   // 0..255

// Max rows a scan list may hold (keeps RAM bounded on the PICO).
static constexpr int MAX_SCAN_RESULTS = 48;
