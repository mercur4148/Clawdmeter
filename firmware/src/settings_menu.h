#pragma once
// The on-device settings menu, on boards with BoardCaps::settings_menu: a
// double tap anywhere (double_tap.h) opens it over everything but a firmware
// update. It holds
//   - brightness: a gauge around the edge of the panel (an LVGL arc) that a
//     finger drags, applied as it moves and kept in NVS on release
//     (brightness.h);
//   - orientation: one button per fixed turn the board advertises
//     (BoardCaps::orient_turns), named by where BoardCaps::orient_edge ends
//     up ("USB Up"...), applied live and kept in NVS (rotation_set);
//   - Done. It also closes after SETTINGS_MENU_IDLE_MS without a touch, when
//     the panel sleeps, or when a firmware update needs the screen.
// While it's up it takes every tap: the director and the touch re-pair hold
// skip them, as they do for the update screen.
#include <stdint.h>

#define SETTINGS_MENU_IDLE_MS 20000UL

void settings_menu_open(void);
void settings_menu_close(void);
bool settings_menu_visible(void);
// Every loop, before lv_timer_handler(): back in front of anything raised
// since (the face moves itself to the front of the top layer when it rises).
void settings_menu_keep_front(void);
// Every loop, after touch: `pressed` is a finger on the panel.
void settings_menu_tick(bool pressed);
// The app sent a new palette (`th`): repaint it if open, as the meters are.
void settings_menu_apply_theme(void);
// The panel changed size (display_geometry.h): rebuild it if open.
void settings_menu_relayout(void);
