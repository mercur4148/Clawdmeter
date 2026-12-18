#include "board.h"
#include <Arduino.h>
#include <Wire.h>

// Nothing gates the panel: no IO expander, no PMU, no power-hold latch. The
// GC9A01 has no reset line (Arduino_GFX sends a software reset) and the
// backlight is a plain GPIO. Only the touch I2C bus needs bringing up here;
// the touch reset is pulsed in touch_hal_init().
extern "C" void board_init(void) {
    // Keep the backlight dark until display_hal_begin() has cleared the GRAM,
    // so power-on garbage never shows.
    pinMode(LCD_BL, OUTPUT);
    digitalWrite(LCD_BL, LOW);

    Wire.begin(IIC_SDA, IIC_SCL, 400000);
}
