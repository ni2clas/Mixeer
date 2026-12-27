# Target: nRF52840 DK (`BOARD=mixeer-nrf52840dk`)

Up to 8 faders with `MIXEER_MOTOR=drv8833` (default). The board is RIOT's
`nrf52840dk` with its PWM moved from the LEDs to the motor pins, see
[riot-boards/mixeer-nrf52840dk](../../riot-boards/mixeer-nrf52840dk).

| Fader | Wiper       | DRV8833 IN1 (PWM)  | DRV8833 IN2 | DRV8833 |
|------:|-------------|--------------------|-------------|---------|
| 0 | AIN0 P0.02 | P1.01 PWM0 ch0 | P1.10 | #0 A |
| 1 | AIN1 P0.03 | P1.02 PWM0 ch1 | P1.11 | #0 B |
| 2 | AIN2 P0.04 | P1.03 PWM0 ch2 | P1.12 | #1 A |
| 3 | AIN3 P0.05 | P1.04 PWM0 ch3 | P1.13 | #1 B |
| 4 | AIN4 P0.28 | P1.05 PWM1 ch0 | P1.14 | #2 A |
| 5 | AIN5 P0.29 | P1.06 PWM1 ch1 | P1.15 | #2 B |
| 6 | AIN6 P0.30 | P1.07 PWM1 ch2 | P1.09 | #3 A |
| 7 | AIN7 P0.31 | P1.08 PWM1 ch3 | P1.00 | #3 B |

- DRV8833 nSLEEP / nFAULT: no pins left, so tie nSLEEP high.
- I2C0 for the future touch / LED chips: P0.26 SDA, P0.27 SCL (kept free)
- Console: UART0 (P0.06/P0.08) via the J-Link virtual COM port

Notes:
- P0.05 (AIN3) is also the UART RTS line to the J-Link chip. RIOT doesn't
  use flow control and the J-Link side is an input, but check fader 3
  first if its readings are odd.
- P1.00 is the SWO trace pin: don't enable tracing.
- Check P1.00 and P1.09 against your DK revision's header pinout.

## Encoders

An encoder in slot *k* (`MIXEER_ENCODERS`) uses the pins of row *k*: A on
the wiper pin (AIN0..7 = P0.02..P0.05, P0.28..P0.31), B on the IN2 pin, the
push button on the IN1 pin; encoder common and switch to GND, internal
pull-ups on all of them. The board's PWM configuration leaves the IN1 pin
of encoder slots out (`MIXEER_FADER_PIN()` in
`riot-boards/mixeer-nrf52840dk/include/periph_conf.h`).

## Screen

SSD1306 OLED on `I2C_DEV(0)`: SCL P0.27, SDA P0.26, VCC 3.3 V. These are the board's
default I2C pins and are not used by the channel slots.
