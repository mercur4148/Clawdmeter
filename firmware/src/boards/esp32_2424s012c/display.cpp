#include "../../hal/display_hal.h"
#include "board.h"
#include <Arduino.h>
#include <Arduino_GFX_Library.h>

// GC9A01 240x240 round IPS over plain 4-wire SPI. No reset line, no panel
// brightness command (backlight is LEDC PWM on LCD_BL), no rotation: the
// board has no accelerometer, so the picture stays upright (USB-C at the
// bottom, as in the vendor demo).

static Arduino_DataBus* bus = nullptr;
static Arduino_GFX*     gfx = nullptr;

static const int     BL_PWM_FREQ = 5000;   // Hz
static const uint8_t BL_PWM_BITS = 8;      // 0..255 duty

void display_hal_init(void) {
    // Arduino_ESP32SPI(dc, cs, sck, mosi, miso)
    bus = new Arduino_ESP32SPI(LCD_DC, LCD_CS, LCD_SCLK, LCD_MOSI, GFX_NOT_DEFINED);
    // Arduino_GC9A01(bus, rst, rotation, ips, w, h). ips=true: the panel
    // needs inversion on (the vendor demo sets invert=true).
    gfx = new Arduino_GC9A01(bus, LCD_RST, 0 /* rotation */, true /* IPS */,
                             LCD_WIDTH, LCD_HEIGHT);
}

void display_hal_begin(void) {
    if (!gfx->begin(LCD_SPI_HZ)) Serial.println("GC9A01 begin failed");
    gfx->fillScreen(0x0000);

    ledcAttach(LCD_BL, BL_PWM_FREQ, BL_PWM_BITS);
    display_hal_set_brightness(200);
}

void display_hal_set_brightness(uint8_t level) {
    ledcWrite(LCD_BL, level);   // active-HIGH backlight
}

void display_hal_draw_bitmap(int32_t x, int32_t y, int32_t w, int32_t h,
                             const uint16_t* pixels) {
    if (gfx) gfx->draw16bitRGBBitmap(x, y, (uint16_t*)pixels, w, h);
}

void display_hal_tick(void) {
    // Fixed orientation, nothing to do.
}

void display_hal_round_area(int32_t* x1, int32_t* y1, int32_t* x2, int32_t* y2) {
    // GC9A01 has no flush-alignment requirement.
    (void)x1; (void)y1; (void)x2; (void)y2;
}
