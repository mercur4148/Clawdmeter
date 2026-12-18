#include "double_tap.h"

void double_tap_clear(DoubleTap* d) {
    d->state = DTAP_IDLE;
    d->at = 0;
}

bool double_tap_step(DoubleTap* d, bool enabled, bool pressed, uint32_t now_ms) {
    if (!enabled) {
        // A finger still down when the gesture stops applying is spent.
        d->state = pressed ? DTAP_SPENT : DTAP_IDLE;
        return false;
    }
    const uint32_t held = now_ms - d->at;
    switch (d->state) {
    case DTAP_IDLE:
        if (pressed) { d->state = DTAP_DOWN1; d->at = now_ms; }
        return false;
    case DTAP_DOWN1:
        if (pressed) {
            if (held > DOUBLE_TAP_PRESS_MAX_MS) d->state = DTAP_SPENT;
        } else {
            d->state = DTAP_UP1;
            d->at = now_ms;
        }
        return false;
    case DTAP_UP1:
        if (pressed) {
            // Too late for a second tap: this press is a new first one.
            d->state = held <= DOUBLE_TAP_GAP_MAX_MS ? DTAP_DOWN2 : DTAP_DOWN1;
            d->at = now_ms;
        } else if (held > DOUBLE_TAP_GAP_MAX_MS) {
            d->state = DTAP_IDLE;
        }
        return false;
    case DTAP_DOWN2:
        if (pressed) {
            if (held > DOUBLE_TAP_PRESS_MAX_MS) d->state = DTAP_SPENT;
            return false;
        }
        d->state = DTAP_IDLE;
        return true;
    case DTAP_SPENT:
        if (!pressed) d->state = DTAP_IDLE;
        return false;
    }
    return false;
}
