# Target: ESP32-S3-DevKitC-1 (`BOARD=esp32s3-devkit`)

Up to 8 faders with `MIXEER_MOTOR=drv8833` (default), up to 4 with `riot`.

| Fader | Wiper (ADC1) | DRV8833 IN1 (PWM) | DRV8833 IN2 | DRV8833 |
|------:|--------------|-------------------|-------------|---------|
| 0 | GPIO1  | GPIO11 | GPIO21 | #0 A |
| 1 | GPIO2  | GPIO12 | GPIO38 | #0 B |
| 2 | GPIO3  | GPIO13 | GPIO39 | #1 A |
| 3 | GPIO4  | GPIO14 | GPIO40 | #1 B |
| 4 | GPIO5  | GPIO15 | GPIO41 | #2 A |
| 5 | GPIO6  | GPIO16 | GPIO42 | #2 B |
| 6 | GPIO7  | GPIO17 | GPIO47 | #3 A |
| 7 | GPIO10 | GPIO18 | GPIO48 | #3 B |

- DRV8833 nSLEEP (all chips): GPIO46. It's a strapping pin with a pull-down,
  so the drivers stay asleep through reset and boot. nFAULT: not connected.
- I2C0 for the future touch / LED chips: GPIO8 SDA, GPIO9 SCL (kept free)
- Console: UART0 (GPIO43/44) on the board's USB-UART port

Files: `periph_override.h` (ADC + PWM pins), `position_adc_params.hpp`,
`motor_drv8833_params.hpp`, `motor_riot_params.h` (L298N example).

Notes:
- The S3's LEDC has 8 PWM channels in total, all used by `PWM_DEV(0)`.
  `periph_override.h` empties the board's `PWM_DEV(1)`, otherwise PWM init
  fails at run time.
- GPIO38 (board v1.1) or GPIO48 (v1.0) also drives the RGB LED, which
  flickers with the motor direction. That's harmless.
- GPIO39..42 are the JTAG pins; use the S3's built-in USB-JTAG instead.
- Avoid GPIO35..37 on modules with octal PSRAM (N8R8 etc.).

## Encoders

An encoder in slot *k* (`MIXEER_ENCODERS`) uses the pins of row *k*: A on
the wiper pin, B on the IN2 pin, the push button on the IN1 pin; encoder
common and switch to GND. All these pins have internal pull-ups. The
encoder takes the IN1 pin over from the PWM after the motor driver started
(`modules/encoder_gpio`).

## Screen

SSD1306 OLED on `I2C_DEV(0)`: SCL GPIO9, SDA GPIO8, VCC 3.3 V. These are the board's
default I2C pins and are not used by the channel slots.
