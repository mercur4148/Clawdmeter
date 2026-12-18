#include "../../hal/input_hal.h"
#include "board.h"
#include <Arduino.h>

// BOOT (GPIO 9, active LOW) is the only
// readable key. It is the primary button; its action is set from the app
// (k1, default Space = push to talk; Brightness is one of the presets).

void input_hal_init(void) {
    pinMode(BTN_BOOT_GPIO, INPUT_PULLUP);
}

bool input_hal_is_held(InputButton btn) {
    switch (btn) {
    case INPUT_BTN_PRIMARY:
        return digitalRead(BTN_BOOT_GPIO) == LOW;
    case INPUT_BTN_SECONDARY:
        return false;   // not present on this board
    }
    return false;
}
