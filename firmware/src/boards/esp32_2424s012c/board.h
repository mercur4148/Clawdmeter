#pragma once

// ESP32-2424S012C(-I) — 1.28" round 240x240 GC9A01 IPS + CST816D capacitive
// touch on an ESP32-C3-MINI-1U (single-core RISC-V @ 160 MHz, 4 MB flash,
// 400 KB SRAM, NO PSRAM, BLE 5). Sold as "ESP32-C3 1.28 inch round LCD".
//
// Pin map from the vendor demo (wiki.icbbuy.com "esp32-c3-1.28-lcd") as used
// by github.com/artis101/esp32roundscreen:
//   GC9A01: SCLK=6, MOSI=7, DC=2, CS=10, no reset line (software reset),
//           backlight on GPIO 3 (active HIGH).
//   CST816D: I2C SDA=4, SCL=5, INT=0, RST=1, address 0x15.
//
// No accelerometer, no battery gauge, no PMU, no audio. The two keys are
// BOOT (GPIO 9, readable) and RST (EN, a hardware reset). Touch is the main
// way in: taps, alerts, update confirmation and the 5 s re-pair hold on the
// pairing hint. BOOT is a configurable primary button (Space by default).

#define BOARD_NAME           "ESP32-2424S012C round 1.28"

// ---- Display geometry ----
#define LCD_WIDTH            240
#define LCD_HEIGHT           240

// ---- GC9A01 4-wire SPI pins ----
#define LCD_SCLK             6
#define LCD_MOSI             7
#define LCD_DC               2
#define LCD_CS               10
#define LCD_RST              -1        // not wired: Arduino_GFX sends SWRESET
#define LCD_SPI_HZ           80000000  // the vendor demo runs 80 MHz; drop to
                                       // 40000000 if the picture shows noise
#define LCD_BL               3         // backlight, LEDC PWM, active HIGH

// ---- I2C bus (touch only) ----
#define IIC_SDA              4
#define IIC_SCL              5

// ---- Touch: CST816D @ 0x15 ----
#define TP_INT               0
#define TP_RST               1
#define TP_ADDR              0x15

// ---- Buttons ----
#define BTN_BOOT_GPIO        9     // BOOT — primary (k1, default Space)

// ---- Capability flags ---- (keep in sync with caps.cpp)
#define BOARD_HAS_SECONDARY_BUTTON 0
#define BOARD_HAS_IMU              0   // no accelerometer on this board
// Orientation (BoardCaps::orient_turns / orient_auto, `ro`): all four fixed
// quarter turns, chosen in the on-device settings menu (double tap) or the
// app; no sensor, so no Auto. Turn 0 is USB at the bottom, 1 USB on the
// right, 2 USB at the top, 3 USB on the left.
#define BOARD_ORIENT_TURNS         0x0F
#define BOARD_ORIENT_AUTO          ORIENT_AUTO_NONE
#define BOARD_HAS_BATTERY          0   // USB powered, no gauge
#define BOARD_HAS_IO_EXPANDER      0
