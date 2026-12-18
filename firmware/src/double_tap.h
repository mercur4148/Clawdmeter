#pragma once
// Double tap on the touchscreen: two short presses close together. Opens the
// settings menu on boards with BoardCaps::settings_menu (settings_menu.h).
// It fires on the second release, so the finger is already up when the menu
// appears and the release can't land on one of its buttons.
//
// Pure (no Arduino / LVGL) so the native tests cover it:
//   pio test -d firmware -e native -f test_double_tap
#include <stdint.h>

#define DOUBLE_TAP_PRESS_MAX_MS 350UL   // each press at most this long (a hold isn't a tap)
#define DOUBLE_TAP_GAP_MAX_MS   400UL   // the second press starts within this of the first release

enum DoubleTapState {
    DTAP_IDLE,      // no finger, nothing pending
    DTAP_DOWN1,     // first press
    DTAP_UP1,       // first tap done, waiting for the second
    DTAP_DOWN2,     // second press
    DTAP_SPENT,     // a hold, or disabled midway: wait for the lift
};

struct DoubleTap {
    DoubleTapState state;
    uint32_t at;    // when the current phase began
};

void double_tap_clear(DoubleTap* d);

// One step per loop. `enabled`: the gesture applies now (panel awake, nothing
// covering the screen). `pressed`: a finger is on the panel. Returns true
// once, on the release that ends a double tap.
bool double_tap_step(DoubleTap* d, bool enabled, bool pressed, uint32_t now_ms);
