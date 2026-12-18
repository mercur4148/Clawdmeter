#include "../../hal/board_caps.h"
#include "board.h"

static const BoardCaps caps = {
    .name = BOARD_NAME,
    .width = LCD_WIDTH,
    .height = LCD_HEIGHT,
    .round_panel = true,      // 1.28" circular glass inscribed in 240x240
    .button_count = (uint8_t)(1 + BOARD_HAS_SECONDARY_BUTTON),   // BOOT
    .orient_turns = BOARD_ORIENT_TURNS,   // board.h
    .orient_auto  = BOARD_ORIENT_AUTO,
    .has_battery  = (bool)BOARD_HAS_BATTERY,
    .has_imu      = (bool)BOARD_HAS_IMU,
    .minimal_ui   = false,    // full animated UI (corner acts: no PSRAM)
    // RST is EN (hardware reset) and BOOT is the primary button, so there is
    // no PWR role: re-pairing is the 5 s touch hold on the pairing hint.
    .has_pwr_button = false,
    .has_touch = true,
    // A double tap opens the settings menu: brightness and orientation.
    .settings_menu = true,
    .orient_edge = "USB",     // the USB-C tab is at the bottom when upright
};

const BoardCaps& board_caps(void) { return caps; }
