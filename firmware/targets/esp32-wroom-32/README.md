# Target: ESP32-DevKitC with WROOM-32 (`BOARD=esp32-wroom-32`)

Up to 6 faders with `MIXEER_MOTOR=drv8833` (default).

| Fader | Wiper (ADC1) | DRV8833 IN1 (PWM) | DRV8833 IN2 | DRV8833 |
|------:|--------------|-------------------|-------------|---------|
| 0 | GPIO34      | GPIO4  | GPIO25 | #0 A |
| 1 | GPIO35      | GPIO16 | GPIO26 | #0 B |
| 2 | GPIO32      | GPIO17 | GPIO27 | #1 A |
| 3 | GPIO33      | GPIO18 | GPIO13 | #1 B |
| 4 | GPIO36 (VP) | GPIO19 | GPIO14 | #2 A |
| 5 | GPIO39 (VN) | GPIO23 | GPIO5  | #2 B |

- GPIO36/39 are printed as VP/VN (or SVP/SVN) on many DevKits; they are
  only needed for faders 4 and 5.
- DRV8833 nSLEEP (all chips): GPIO2. It's a strapping pin that is low at
  boot, so the drivers stay asleep while GPIO5 and GPIO14 glitch during
  boot. nFAULT: not connected.
- I2C0 for the future touch / LED chips: GPIO21 SDA, GPIO22 SCL (kept free)
- Console: UART0 (GPIO1/3) on the board's USB-UART port

Why only 6: the WROOM-32 brings out 6 ADC1 inputs (ADC2 is unusable with
WiFi), and each fader also needs 2 outputs. 8 faders need ADC2 plus an I/O
expander for the IN2 lines, or a different MCU.

Notes:
- The remaining strapping pins GPIO0/12/15 are left unused on purpose.
- GPIO5/18/19/23 are also the default `SPI_DEV(0)` pins: pick others for an
  SPI LED driver.

## Encoders

An encoder in slot *k* (`MIXEER_ENCODERS`) uses the pins of row *k*: A on
the wiper pin, B on the IN2 pin, the push button on the IN1 pin; encoder
common and switch to GND. The wiper pins of slots 0, 1, 4 and 5 (GPIO34,
35, 36, 39) are input only **without internal pull-ups**: an encoder there
needs a 10 kΩ pull-up from A to 3V3 (KY-040 style boards have one). Slots 2
and 3, and all B and switch pins, use internal pull-ups.

## Screen

SSD1306 OLED on `I2C_DEV(0)`: SCL GPIO22, SDA GPIO21, VCC 3.3 V. These are the board's
default I2C pins and are not used by the channel slots.
