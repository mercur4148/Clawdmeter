#include "../../hal/touch_hal.h"
#include "../../orientation.h"
#include "../../rotation_transition.h"
#include "board.h"
#include <Arduino.h>
#include <Wire.h>

// CST816D capacitive touch over I2C @ 0x15, minimal inline reader (the same
// FocalTech-style layout as the SpotPear / AMOLED-1.8 readers):
//   reg 0x02:        low nibble = active finger count
//   reg 0x03 / 0x04: X high (low nibble) + X low
//   reg 0x05 / 0x06: Y high (low nibble) + Y low
//   reg 0xFE:        DisAutoSleep (write non-zero to keep the chip awake)
//
// Coordinates come out aligned with the GC9A01 at rotation 0 (the vendor
// demo passes them to LVGL unchanged). If they come out mirrored on a unit,
// fix it HERE (see docs/porting/hal-contract.md). On a turn they are mapped
// into the frame the panel shows (orient_map_touch), following the turn the
// panel has actually switched to (rotation_transition_shown), so touch never
// runs ahead of the picture.

static volatile bool touch_data_ready = false;
static bool     touch_pressed = false;
static uint16_t touch_x = 0;
static uint16_t touch_y = 0;

static void IRAM_ATTR touch_isr(void) {
    touch_data_ready = true;
}

static void cst816_write(uint8_t reg, uint8_t val) {
    Wire.beginTransmission(TP_ADDR);
    Wire.write(reg);
    Wire.write(val);
    Wire.endTransmission();
}

static void touch_poll(void) {
    Wire.beginTransmission(TP_ADDR);
    Wire.write(0x02);
    if (Wire.endTransmission(false) != 0) { touch_pressed = false; return; }
    if (Wire.requestFrom((uint8_t)TP_ADDR, (uint8_t)5) != 5) { touch_pressed = false; return; }
    uint8_t fingers = Wire.read() & 0x0F;
    uint8_t xH = Wire.read();
    uint8_t xL = Wire.read();
    uint8_t yH = Wire.read();
    uint8_t yL = Wire.read();
    if (fingers == 0 || fingers > 2) {
        touch_pressed = false;
        return;
    }
    uint16_t x = ((uint16_t)(xH & 0x0F) << 8) | xL;
    uint16_t y = ((uint16_t)(yH & 0x0F) << 8) | yL;
    int ox, oy;
    orient_map_touch(rotation_transition_shown(), LCD_WIDTH, LCD_HEIGHT, x, y, &ox, &oy);
    touch_x = (uint16_t)ox;
    touch_y = (uint16_t)oy;
    touch_pressed = true;
}

void touch_hal_init(void) {
    pinMode(TP_RST, OUTPUT);
    digitalWrite(TP_RST, LOW);
    delay(10);
    digitalWrite(TP_RST, HIGH);
    delay(300);   // the vendor driver waits 300 ms before talking to it

    Wire.beginTransmission(TP_ADDR);
    Wire.write(0xA7);   // chip id
    if (Wire.endTransmission(false) == 0 && Wire.requestFrom((uint8_t)TP_ADDR, (uint8_t)1) == 1) {
        Serial.printf("Touch CST816D ID=0x%02X (addr 0x%02X)\n", Wire.read(), TP_ADDR);
    } else {
        Serial.printf("Touch ID read failed (addr 0x%02X)\n", TP_ADDR);
    }

    // Keep the controller out of auto sleep (as the vendor demo does): asleep
    // it NAKs I2C and the first tap after a pause can be lost. USB powered,
    // so the few mA don't matter.
    cst816_write(0xFE, 0xFF);

    pinMode(TP_INT, INPUT_PULLUP);
    attachInterrupt(TP_INT, touch_isr, FALLING);
    Serial.println("Touch attached on INT pin");
}

void touch_hal_read(uint16_t* x, uint16_t* y, bool* pressed) {
    if (touch_data_ready) {
        touch_data_ready = false;
        touch_poll();
    } else if (touch_pressed) {
        // The finger-up report can land between polls: keep reading while
        // pressed so release is never missed (the 5 s pairing hold and long
        // presses depend on a clean release). One 5-byte read is ~0.2 ms.
        touch_poll();
    }
    *x = touch_x;
    *y = touch_y;
    *pressed = touch_pressed;
}
