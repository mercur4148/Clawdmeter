#include "settings_menu.h"

#include <Arduino.h>
#include <stdio.h>
#include <lvgl.h>

#include "brightness.h"
#include "clawd_director.h"
#include "clawd_prefs.h"
#include "display_geometry.h"
#include "hal/board_caps.h"
#include "idle.h"
#include "ota_ui.h"
#include "theme.h"

LV_FONT_DECLARE(font_styrene_14);
LV_FONT_DECLARE(font_styrene_16);
LV_FONT_DECLARE(font_styrene_20);
LV_FONT_DECLARE(font_styrene_24);

// Built when it opens and deleted when it closes, so it costs no memory the
// rest of the time (the C3 and C6 boards have no PSRAM).
static lv_obj_t* panel = nullptr;
static lv_obj_t* pct_label = nullptr;
static lv_obj_t* arc = nullptr;
static lv_obj_t* cap_label = nullptr;
static lv_obj_t* done_btn = nullptr;
static lv_obj_t* turn_btn[5] = {};   // turns 0..3, then Auto
static uint32_t  last_touch_ms = 0;

#define AUTO_SLOT 4

// Where the bottom edge (BoardCaps::orient_edge) is with the picture upright
// to you, per turn. Turn n is the picture n clockwise quarter turns from
// upright, so you hold the board n quarter turns the other way: one turn
// puts the bottom edge on your right.
static const char* const TURN_NAME[4] = {"Down", "Right", "Up", "Left"};

static void set_pct_text(int pct) {
    if (pct_label) lv_label_set_text_fmt(pct_label, "%d%%", pct);
}

// A button in the live palette: lit (the orientation shown) or not.
static void paint_button(lv_obj_t* b, bool on) {
    if (!b) return;
    lv_obj_set_style_bg_color(b, on ? THEME_ACCENT : THEME_PANEL, 0);
    lv_obj_set_style_bg_color(b, THEME_BAR_BG, LV_STATE_PRESSED);
    lv_obj_t* l = lv_obj_get_child(b, 0);
    if (l) lv_obj_set_style_text_color(l, on ? THEME_BG : THEME_TEXT, 0);
}

static void paint_buttons(void) {
    const int8_t ro = rotation_get();
    for (int i = 0; i < 5; i++)
        paint_button(turn_btn[i], (i == AUTO_SLOT) ? ro == ROTATION_AUTO : ro == i);
}

// Every colour the menu uses, from the live palette (theme_palette.h): at
// build, and again when the app sends a new palette while it's open.
static void paint(void) {
    if (!panel) return;
    lv_obj_set_style_bg_color(panel, THEME_BG, 0);
    lv_obj_set_style_arc_color(arc, THEME_BAR_BG, LV_PART_MAIN);
    lv_obj_set_style_arc_color(arc, THEME_ACCENT, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(arc, THEME_TEXT, LV_PART_KNOB);
    lv_obj_set_style_text_color(pct_label, THEME_TEXT, 0);
    if (cap_label) lv_obj_set_style_text_color(cap_label, THEME_DIM, 0);
    paint_buttons();
    paint_button(done_btn, false);
}

static void on_arc(lv_event_t* e) {
    lv_obj_t* arc = (lv_obj_t*)lv_event_get_target(e);
    const lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_VALUE_CHANGED) {
        const int pct = lv_arc_get_value(arc);
        brightness_set(brightness_level_of_pct(pct));
        set_pct_text(pct);
    } else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
        brightness_save();   // one NVS write per drag, not one per step
    }
}

static void on_turn(lv_event_t* e) {
    const int slot = (int)(intptr_t)lv_event_get_user_data(e);
    const int8_t ro = slot == AUTO_SLOT ? ROTATION_AUTO : (int8_t)slot;
    // Applied by the board's display_hal_tick on the next loop (the shared
    // rotation transition), saved to NVS here.
    if (rotation_set(ro)) paint_buttons();
}

static void on_done(lv_event_t* e) {
    (void)e;
    settings_menu_close();
}

static lv_obj_t* make_button(lv_obj_t* parent, const char* text, const lv_font_t* font,
                             int16_t w, int16_t h, int16_t x, int16_t y) {
    lv_obj_t* b = lv_obj_create(parent);
    lv_obj_remove_style_all(b);
    lv_obj_set_size(b, w, h);
    lv_obj_align(b, LV_ALIGN_CENTER, x, y);
    lv_obj_set_style_radius(b, h / 2, 0);
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
    lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(b, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t* l = lv_label_create(b);
    lv_obj_set_style_text_font(l, font, 0);
    lv_label_set_text(l, text);
    lv_obj_center(l);
    return b;
}

static void build(void) {
    const BoardCaps& c = board_caps();
    const DisplayGeometry g = display_geometry();
    const int16_t side = g.width < g.height ? g.width : g.height;

    panel = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(panel);
    lv_obj_set_size(panel, g.width, g.height);
    lv_obj_set_style_bg_opa(panel, LV_OPA_COVER, 0);
    // Taps that miss every control land here, not on the meters underneath.
    lv_obj_add_flag(panel, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(panel, LV_OBJ_FLAG_SCROLLABLE);

    // The brightness gauge: three quarters of a ring just inside the edge
    // (inside the glass on a round panel), open at the bottom where Done sits.
    const int16_t arc_d = (int16_t)(side - 10);
    const int16_t arc_w = (int16_t)(arc_d / 16);
    const int16_t inner = (int16_t)(arc_d / 2 - arc_w - 2);   // radius left inside the ring
    const bool big = inner >= 160;

    arc = lv_arc_create(panel);
    lv_obj_remove_style_all(arc);
    lv_obj_set_size(arc, arc_d, arc_d);
    lv_obj_center(arc);
    lv_arc_set_rotation(arc, 0);
    lv_arc_set_bg_angles(arc, 135, 45);   // clockwise from bottom left to bottom right
    lv_arc_set_mode(arc, LV_ARC_MODE_NORMAL);
    lv_arc_set_range(arc, BRIGHTNESS_MIN_PCT, 100);
    const int pct = brightness_pct_of_level(brightness_get());
    lv_arc_set_value(arc, pct);
    lv_obj_set_style_arc_width(arc, arc_w, LV_PART_MAIN);
    lv_obj_set_style_arc_opa(arc, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_arc_rounded(arc, true, LV_PART_MAIN);
    lv_obj_set_style_arc_width(arc, arc_w, LV_PART_INDICATOR);
    lv_obj_set_style_arc_opa(arc, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(arc, true, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(arc, LV_OPA_COVER, LV_PART_KNOB);
    lv_obj_set_style_radius(arc, LV_RADIUS_CIRCLE, LV_PART_KNOB);
    lv_obj_set_style_pad_all(arc, 2, LV_PART_KNOB);
    // Only the ring takes the finger, so the buttons inside it and the gap
    // between them never move the brightness.
    lv_obj_add_flag(arc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(arc, LV_OBJ_FLAG_ADV_HITTEST);
    lv_obj_add_event_cb(arc, on_arc, LV_EVENT_ALL, nullptr);

    const lv_font_t* pct_font = big ? &font_styrene_24 : &font_styrene_20;
    const lv_font_t* btn_font = big ? &font_styrene_20 : &font_styrene_16;
    const lv_font_t* cap_font = big ? &font_styrene_16 : &font_styrene_14;

    pct_label = lv_label_create(panel);
    lv_obj_set_style_text_font(pct_label, pct_font, 0);
    set_pct_text(pct);
    lv_obj_align(pct_label, LV_ALIGN_CENTER, 0, (int16_t)(-inner * 78 / 100));

    // The orientation pad: each button sits on the side the bottom edge is
    // on when you pick it, so the lit one is always next to the port.
    const int16_t bw = (int16_t)(inner * 56 / 100);
    const int16_t bh = (int16_t)(inner * 34 / 100);
    const int16_t dy = (int16_t)(inner * 42 / 100);
    const int16_t dx = (int16_t)(inner * 56 / 100);
    static const int8_t POS[4][2] = {{0, 1}, {1, 0}, {0, -1}, {-1, 0}};   // turn -> (x, y) sign
    for (int t = 0; t < 4; t++) {
        turn_btn[t] = nullptr;
        if (!((c.orient_turns >> t) & 1u)) continue;
        turn_btn[t] = make_button(panel, TURN_NAME[t], btn_font, bw, bh,
                                  (int16_t)(POS[t][0] * dx), (int16_t)(POS[t][1] * dy));
        lv_obj_add_event_cb(turn_btn[t], on_turn, LV_EVENT_CLICKED, (void*)(intptr_t)t);
    }
    turn_btn[AUTO_SLOT] = nullptr;
    cap_label = nullptr;
    if (c.orient_auto) {
        turn_btn[AUTO_SLOT] = make_button(panel, "Auto", cap_font, (int16_t)(bw * 9 / 10), bh, 0, 0);
        lv_obj_add_event_cb(turn_btn[AUTO_SLOT], on_turn, LV_EVENT_CLICKED, (void*)(intptr_t)AUTO_SLOT);
    } else if (c.orient_turns) {
        cap_label = lv_label_create(panel);
        lv_obj_set_style_text_font(cap_label, cap_font, 0);
        lv_label_set_text(cap_label, c.orient_edge ? c.orient_edge : "Bottom");
        lv_obj_align(cap_label, LV_ALIGN_CENTER, 0, 0);
    }

    done_btn = make_button(panel, "Done", btn_font, (int16_t)(bw * 13 / 10), (int16_t)(bh * 85 / 100),
                           0, (int16_t)(inner * 82 / 100));
    lv_obj_add_event_cb(done_btn, on_done, LV_EVENT_CLICKED, nullptr);
    paint();
}

void settings_menu_open(void) {
    if (panel || !board_caps().settings_menu) return;
    build();
    last_touch_ms = millis();
    // The double tap's first tap may have sent Clawd peeking: his face would
    // rise over the menu. Send him home under it instead.
    director_cover();
    Serial.println("Settings menu: open");
}

void settings_menu_close(void) {
    if (!panel) return;
    brightness_save();   // in case a drag's release never arrived
    // Deleted asynchronously: Done closes it from inside its own click event.
    lv_obj_delete_async(panel);
    panel = nullptr;
    pct_label = nullptr;
    arc = nullptr;
    cap_label = nullptr;
    done_btn = nullptr;
    for (int i = 0; i < 5; i++) turn_btn[i] = nullptr;
    Serial.println("Settings menu: closed");
}

bool settings_menu_visible(void) { return panel != nullptr; }

void settings_menu_keep_front(void) {
    if (!panel) return;
    lv_obj_t* top = lv_obj_get_parent(panel);
    if (lv_obj_get_index(panel) != (int32_t)lv_obj_get_child_count(top) - 1) lv_obj_move_foreground(panel);
}

void settings_menu_tick(bool pressed) {
    if (!panel) return;
    const uint32_t now = millis();
    if (pressed) last_touch_ms = now;
    if (ota_ui_visible() || idle_is_asleep() || now - last_touch_ms > SETTINGS_MENU_IDLE_MS)
        settings_menu_close();
}

void settings_menu_apply_theme(void) { paint(); }

void settings_menu_relayout(void) {
    if (!panel) return;
    lv_obj_delete(panel);   // between frames, never inside an event
    panel = nullptr;
    build();
}
