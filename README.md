# Mixeer

A motorized fader controller built on [RIOT OS](https://riot-os.org) in C++17,
paired with a companion app on a Linux host for setting channel volume and mute.

- 1–8 motorized faders: [Adafruit 5466](https://www.adafruit.com/product/5466)
  (10 kΩ linear, 100 mm travel, 6–10 V DC motor that also runs at 5 V,
  capacitive touch pad on the slider)
- TI DRV8833 dual H-bridges, one per two faders (up to 4 chips)
- Capacitive touch on the knobs (**placeholder**, sensor not chosen yet)
- 1–8 mute LEDs (**placeholder**, driver not chosen yet)

## Getting started

```sh
nix-shell     # toolchains, esptool, openocd, ...; fetches RIOT 2026.10 on first run

make -C firmware BOARD=native64 all term                  # simulator, no hardware
make -C firmware BOARD=esp32s3-devkit MIXEER_FADERS=8 flash term
make -C firmware BOARD=mixeer-nrf52840dk MIXEER_FADERS=4 flash term
make -C firmware BOARD=esp32-wroom-32 MIXEER_FADERS=6 flash term
```

| `BOARD`             | Hardware                    | Max faders | Pin map |
|---------------------|-----------------------------|-----------:|---------|
| `esp32s3-devkit`    | ESP32-S3-DevKitC-1 (default) | 8 | [pinmaps/esp32s3-devkit](firmware/pinmaps/esp32s3-devkit/mixeer_board.hpp) |
| `mixeer-nrf52840dk` | nRF52840 DK                 | 8 | [pinmaps/mixeer-nrf52840dk](firmware/pinmaps/mixeer-nrf52840dk/mixeer_board.hpp) |
| `esp32-wroom-32`    | ESP32-DevKitC (WROOM-32)    | 6 | [pinmaps/esp32-wroom-32](firmware/pinmaps/esp32-wroom-32/mixeer_board.hpp) |
| `native64`          | host simulation             | 8 | [pinmaps/native64](firmware/pinmaps/native64/mixeer_board.hpp) |

RIOT is pinned to the 2026.10 release by commit hash in
[scripts/fetch-riot.sh](scripts/fetch-riot.sh) and lives in the gitignored
`RIOT/` directory. It is not a git submodule because this repository uses
SHA-256 object IDs and RIOT's uses SHA-1.

The classic ESP32 stops at 6 faders: the WROOM-32 brings out only 6 ADC1
inputs, and the GPIOs run out at 6 × (PWM + direction).

## Wiring (per fader)

```
 3V3 ── pot end ─┐
                 ├─ wiper ──► ADC input          (pin map: wiper)
 GND ── pot end ─┘
 MCU PWM  ──► DRV8833 xIN1                       (pin map: IN1)
 MCU GPIO ──► DRV8833 xIN2                       (pin map: IN2)
 DRV8833 xOUT1/xOUT2 ──► motor                   (either polarity, see below)
 VM: 5 V motor supply, common GND with the MCU
 nSLEEP: pin map, or tied high if the pin map has none
```

Fader `2k` uses bridge A of DRV8833 `#k`, fader `2k+1` bridge B.

The motor polarity and the pot orientation don't matter. `cal` drives each
fader into both end stops, learns the raw ADC span and detects a reversed
motor. Calibration is kept in RAM only for now, so run `cal all` after
every reset.

### Motor drive

The DRV8833 has no enable pin, so the PWM goes straight onto IN1 and IN2 is a
plain GPIO. That needs only one PWM channel per motor, which is what makes 8
faders fit the ESP32-S3's 8 LEDC channels. Forward runs in fast decay and
reverse in slow decay, so torque differs a little between directions; the
position loop absorbs it.

## Bring-up shell

| Command | |
|---|---|
| `status` | mode, raw ADC, position, target, duty, touch, calibration of every fader |
| `set <ch\|all> <0..1023>` | move fader(s) |
| `motor <ch> <-1000..1000> [ms]` | raw motor drive, default 200 ms; check wiring with this first |
| `cal <ch\|all>` | calibrate end stops (**faders move to both ends**) |
| `tune [kp_x16 kd duty_min deadband]` | show / change the position controller |
| `watch on\|off` | print `moved <ch> <pos>` while a fader is moved by hand |
| `sim touch <ch> <0\|1>`, `sim move <ch> <pos>` | native64 only: act as the user's hand |

Suggested first run on real hardware: `motor 0 400 100` (does it move?),
`cal 0`, `set 0 512`. Then raise `duty_min` until small moves are reliable,
and adjust `kp_x16` / `kd` until it stops overshooting.

## Firmware structure

```
firmware/
  Makefile               BOARD, MIXEER_FADERS (1..8)
  main.cpp               startup
  fader_control.cpp      1 kHz control loop: Idle / Seek / Manual / Direct / Calibrate
  fader_io.cpp           ADC + DRV8833 from the board pin map
  fader_io_sim.cpp       simulated faders for native64
  drv8833.cpp            one DRV8833 H-bridge (PWM on IN1, GPIO on IN2)
  touch.cpp              PLACEHOLDER: always "not touched" on hardware
  mute_leds.cpp          PLACEHOLDER: stores the LED state only
  shell_cmds.cpp         bring-up shell + event printer
  esp32_adc.c            ESP32 ADC attenuation (RIOT's header isn't C++ safe)
  include/mixeer/        headers
  pinmaps/<BOARD>/       mixeer_board.hpp (+ periph_override.h on ESP32x)
  boards/mixeer-nrf52840dk/  RIOT board: nRF52840 DK with PWM on the motor pins
```

Without a touch sensor, the loop detects hand movement once a fader drifts more
than 2 % from its target. The hand always wins: targets sent while a fader is
held are dropped.

## Open items

- [ ] Touch sensing (CAP1188 / MPR121 / ...)
- [ ] Mute LED driver (I2C expander / 74HC595 / touch IC LED outputs)
- [ ] Store calibration in flash
- [ ] Tune the controller on real faders
- [ ] Host protocol + Linux companion app
