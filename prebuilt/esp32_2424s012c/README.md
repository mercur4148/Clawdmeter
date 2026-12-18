# Prebuilt firmware: ESP32-2424S012C 1.28" round

Built with `pio run -d firmware -e esp32_2424s012c` from the
`board/esp32-2424s012c` branch (on top of `6d50652`), with the on-device
settings menu: double tap for brightness and orientation. The build
reports version `dev`.

| File | Write at | What |
| --- | --- | --- |
| `clawdmeter-esp32_2424s012c.factory.bin` | `0x0` | Everything: bootloader, partition table, app. For a new board. |
| `clawdmeter-esp32_2424s012c.app.bin` | `0x10000` | The app alone, for a board that already runs Clawdmeter. |

SHA-256:

```
645eaed82d780f2d4a5df3f216205333a2a6deb7d18ec8532b0b871ddd1d5c94  clawdmeter-esp32_2424s012c.factory.bin
fa8419eb89347e637430b2c1eca7c1d2cce2407d36435a9ecb74c0d1900163af  clawdmeter-esp32_2424s012c.app.bin
```

Flash over USB (replace `COM8` with the board's port).

On a board that already runs Clawdmeter, write the app alone. This keeps
the Bluetooth pairing and the saved settings (brightness, orientation),
which live in NVS at `0x9000`:

```powershell
esptool --chip esp32c3 --port COM8 write-flash 0x10000 clawdmeter-esp32_2424s012c.app.bin
```

On a new board, write the full image. It also blanks NVS, so the board
forgets any pairing and you pair it again from the computer:

```powershell
esptool --chip esp32c3 --port COM8 write-flash 0x0 clawdmeter-esp32_2424s012c.factory.bin
```
