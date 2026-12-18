# ESP32-2424S012C round 1.28" — `esp32_2424s012c`

Hardware notes for this board. Shared firmware rules are in `firmware/CLAUDE.md`.

Sunton-style ESP32-2424S012C(-I): 1.28" **round** 240×240 **GC9A01** IPS over 4-wire SPI, **CST816D** touch @ 0x15, on an **ESP32-C3-MINI-1U** (single-core RISC-V, 4 MB flash, 400 KB SRAM, **no PSRAM**). Pins come from the vendor demo (wiki.icbbuy.com `esp32-c3-1.28-lcd`, github.com/artis101/esp32roundscreen).

- Display: SCLK=6, MOSI=7, DC=2, CS=10, **no reset line** (Arduino_GFX sends SWRESET). Inversion on (`ips=true`). The vendor demo runs SPI at 80 MHz; drop `LCD_SPI_HZ` to 40 MHz if a unit shows noise.
- Backlight: GPIO 3, active HIGH, LEDC PWM. `board_init()` holds it LOW until the panel has been cleared.
- Touch: CST816D, SDA=4, SCL=5, INT=0, RST=1. Auto sleep is disabled (reg 0xFE) as in the vendor driver. Coordinates match the panel at rotation 0, no swap or mirror. Read while pressed so a missed finger-up report can't leave a stuck press.
- **No accelerometer**, but four fixed turns (`BOARD_ORIENT_TURNS` 0x0F, no Auto): `display_hal_tick` runs the shared `rotation_transition_tick` with `gfx->setRotation(turn)`, and `touch.cpp` maps through `orient_map_touch(rotation_transition_shown(), …)`. Turn 0 is USB down, 1 USB right, 2 USB up, 3 USB left (setRotation's clockwise turns); square panel, so a turn never relayouts.
- **Settings menu** (`settings_menu = true`, `orient_edge = "USB"`): a double tap opens it: brightness on a 270° gauge around the edge (5–100 %, NVS `brt_lvl` on release) and Down/Right/Up/Left buttons for the USB side (NVS `rotation`). It closes on Done, after 20 s untouched, on display sleep, or for a firmware update.
- Buttons: BOOT (GPIO 9) is the primary button (k1, default Space). RST is EN (hardware reset), so `has_pwr_button = false`: re-pairing is the 5 s touch hold on the pairing hint, and brightness is a k1 preset in the app.
- No battery gauge, no PMU, no codec or buzzer (`sound.cpp` no-op).
- USB is the C3's USB-Serial-JTAG: the env needs `ARDUINO_USB_CDC_ON_BOOT=1` and `ARDUINO_USB_MODE=1`.
- 4 MB flash: `huge_app.csv` (3 MB app, no OTA slot), so Bluetooth updates report slot 0; flash over USB.
- No PSRAM: `screenshot` is compiled out (`LV_USE_SNAPSHOT=0`) and Clawd plays corner acts, as on the C6 boards. The C3 has less SRAM than the C6, so watch the free-heap line at boot after changes that allocate.
