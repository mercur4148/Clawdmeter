#include "brightness.h"
#include "idle.h"
#include <Preferences.h>
#include <Arduino.h>

// NVS: "brt_lvl" is the PWM level (0..255). Older firmware kept an index into
// the four steps as "brt_idx"; that is read when there's no level yet, so an
// update keeps the brightness someone chose.
static uint8_t cur = BRIGHTNESS_DEFAULT;
static int     saved = -1;   // what NVS holds, -1 = nothing yet

static uint8_t clamp_level(uint8_t level) {
    const uint8_t lo = brightness_level_of_pct(BRIGHTNESS_MIN_PCT);
    return level < lo ? lo : level;
}

void brightness_init(void) {
    Preferences prefs;
    prefs.begin("clawdmeter", true);
    if (prefs.isKey("brt_lvl")) {
        saved = prefs.getUChar("brt_lvl", BRIGHTNESS_DEFAULT);
        cur = clamp_level((uint8_t)saved);
    } else {
        const uint8_t idx = prefs.getUChar("brt_idx", 0xFF);
        if (idx < BRIGHTNESS_STEP_COUNT) cur = BRIGHTNESS_STEPS[idx];
    }
    prefs.end();

    idle_set_awake_brightness(cur);
    Serial.printf("Brightness init: level=%u\n", cur);
}

void brightness_set(uint8_t level) {
    level = clamp_level(level);
    if (level == cur) return;
    cur = level;
    idle_set_awake_brightness(cur);
}

void brightness_save(void) {
    if (saved == cur) return;
    Preferences prefs;
    prefs.begin("clawdmeter", false);
    prefs.putUChar("brt_lvl", cur);
    prefs.end();
    saved = cur;
    Serial.printf("Brightness saved: level=%u\n", cur);
}

void brightness_cycle(void) {
    cur = brightness_next_step(cur);
    idle_set_awake_brightness(cur);
    brightness_save();
}

uint8_t brightness_get(void) {
    return cur;
}
