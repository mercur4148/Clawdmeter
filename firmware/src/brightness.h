#pragma once
#include <stdint.h>

// User-controlled display brightness, persisted to NVS. The middle (PWR)
// button short-press cycles through the levels via brightness_cycle(); the
// settings menu (settings_menu.h) sets any level in between.
// idle owns the actual panel brightness, so this routes the chosen level
// through idle_set_awake_brightness().
void    brightness_init(void);    // load saved level from NVS and apply
void    brightness_cycle(void);   // advance to next level, save, apply
uint8_t brightness_get(void);     // current PWM level (0..255)
void    brightness_set(uint8_t level);   // apply now, not saved (a drag in progress)
void    brightness_save(void);           // keep the current level (NVS, only if it changed)

// ---- Pure helpers (test_brightness) ----

// The cycle's steps. The default (index 2) is 200, the old fixed level.
#define BRIGHTNESS_STEP_COUNT 4
static const uint8_t BRIGHTNESS_STEPS[BRIGHTNESS_STEP_COUNT] = {64, 128, 200, 255};
#define BRIGHTNESS_DEFAULT 200
// The menu never goes darker than this: at 0 the menu itself can't be seen.
#define BRIGHTNESS_MIN_PCT 5

// The next step above `level`, wrapping to the first: a level the menu set
// between two steps goes on to the next one up.
static inline uint8_t brightness_next_step(uint8_t level) {
    for (int i = 0; i < BRIGHTNESS_STEP_COUNT; i++)
        if (BRIGHTNESS_STEPS[i] > level) return BRIGHTNESS_STEPS[i];
    return BRIGHTNESS_STEPS[0];
}

static inline int brightness_clamp_pct(int pct) {
    return pct < BRIGHTNESS_MIN_PCT ? BRIGHTNESS_MIN_PCT : pct > 100 ? 100 : pct;
}

// Percent (as the menu shows it) to PWM level and back, rounded.
static inline uint8_t brightness_level_of_pct(int pct) {
    return (uint8_t)((brightness_clamp_pct(pct) * 255 + 50) / 100);
}

static inline int brightness_pct_of_level(uint8_t level) {
    return brightness_clamp_pct((level * 100 + 127) / 255);
}
