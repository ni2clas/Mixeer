# Mixeer

A motorized fader controller built on [RIOT OS](https://riot-os.org) in C++17,
paired with a companion app on a Linux host for setting channel volume and mute.

- 1–8 motorized faders: [Adafruit 5466](https://www.adafruit.com/product/5466)
  (10 kΩ linear, 100 mm travel, 6–10 V DC motor that also runs at 5 V,
  capacitive touch pad on the slider)
- TI DRV8833 dual H-bridges, one per two faders (up to 4 chips), or any
  H-bridge RIOT's `motor_driver` supports
- Capacitive touch on the knobs (**placeholder**, sensor not chosen yet)
- 1–8 mute LEDs (**placeholder**, driver not chosen yet)

Boards and hardware components are interchangeable at compile time:

```sh
make -C firmware BOARD=<target> MIXEER_FADERS=<1..8> \
     MIXEER_MOTOR=<drv8833|riot|sim> MIXEER_POSITION=<adc|sim> \
     MIXEER_TOUCH=<none|sim> MIXEER_MUTE_LEDS=<none>
```

Each target sets sensible defaults, so usually only `BOARD` and
`MIXEER_FADERS` are needed. See [targets/](firmware/targets/README.md) and
[modules/](firmware/modules/README.md) for how to add boards and components.

## Getting started

```sh
nix-shell     # toolchains, esptool, openocd, ...; fetches RIOT 2026.10 on first run

make -C firmware BOARD=native64 all term                  # simulator, no hardware
make -C firmware BOARD=esp32s3-devkit MIXEER_FADERS=8 flash term
make -C firmware BOARD=mixeer-nrf52840dk MIXEER_FADERS=4 flash term
make -C firmware BOARD=esp32-wroom-32 MIXEER_FADERS=6 flash term
```

| `BOARD`             | Hardware                     | Motor drivers | Max faders | Pin map |
|---------------------|------------------------------|---------------|-----------:|---------|
| `esp32s3-devkit`    | ESP32-S3-DevKitC-1 (default) | drv8833, riot | 8 (riot: 4) | [targets/esp32s3-devkit](firmware/targets/esp32s3-devkit/README.md) |
| `mixeer-nrf52840dk` | nRF52840 DK                  | drv8833       | 8 | [targets/mixeer-nrf52840dk](firmware/targets/mixeer-nrf52840dk/README.md) |
| `esp32-wroom-32`    | ESP32-DevKitC (WROOM-32)     | drv8833       | 6 | [targets/esp32-wroom-32](firmware/targets/esp32-wroom-32/README.md) |
| `native64`          | host simulation              | sim           | 8 | [targets/native64](firmware/targets/native64/README.md) |

RIOT is pinned to the 2026.10 release by commit hash in
[scripts/fetch-riot.sh](scripts/fetch-riot.sh) and lives in the gitignored
`RIOT/` directory. It is not a git submodule because this repository uses
SHA-256 object IDs and RIOT's uses SHA-1.

The classic ESP32 stops at 6 faders: the WROOM-32 brings out only 6 ADC1
inputs, and the GPIOs run out at 6 × (PWM + direction). The `riot` example
on the ESP32-S3 drives L298N-style bridges, which need two direction pins
per motor, so pins run out at 4.

## Wiring (per fader)

```
 3V3 ── pot end ─┐
                 ├─ wiper ──► ADC input          (target: position_adc_params.hpp)
 GND ── pot end ─┘
 MCU PWM  ──► DRV8833 xIN1                       (target: motor_drv8833_params.hpp)
 MCU GPIO ──► DRV8833 xIN2
 DRV8833 xOUT1/xOUT2 ──► motor                   (either polarity, see below)
 VM: 5 V motor supply, common GND with the MCU
 nSLEEP: from the target's params, or tied high if it has none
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
| `sim touch <ch> <0\|1>`, `sim move <ch> <pos>` | native64 only (added by `fader_sim`): act as the user's hand |

Suggested first run on real hardware: `motor 0 800 150` (does it move,
and does it move fader 0?), `cal 0`, `set 0 512`. If seeks stop short with
"target not reached", raise `duty_min`; if they overshoot, lower it or adjust
`kp_x16` / `kd`. Adafruit 5466 faders on a 5 V motor supply need about
duty 800-900 to move at all (less in the reverse direction), which is why
`duty_min` defaults to 850 and calibration drives at 900. Below that,
`motor` pulses do nothing.

## Firmware structure

```
firmware/
  Makefile               BOARD, MIXEER_FADERS, component selection
  main.cpp               startup
  fader_control.cpp      1 kHz control loop: Idle / Seek / Manual / Direct / Calibrate
  shell_cmds.cpp         bring-up shell + event printer
  include/mixeer/        shared config + component interfaces:
                           motor.hpp  position.hpp  touch.hpp  mute_leds.hpp
  modules/               component implementations, one RIOT module each:
    motor_drv8833/         TI DRV8833 (PWM on IN1, GPIO on IN2)
    motor_riot/            RIOT motor_driver (L298N, L293D, TB6612, ...)
    position_adc/          pot wiper on an MCU ADC input
    touch_none/            PLACEHOLDER: no touch sensor
    mute_leds_none/        PLACEHOLDER: stores the LED state only
    fader_sim/ + motor_sim/ position_sim/ touch_sim/   simulator (native64)
  targets/<BOARD>/       per board: target.mk + params header per component
  riot-boards/           RIOT board definitions not in RIOT
    mixeer-nrf52840dk/     nRF52840 DK with PWM on the motor pins
```

The control loop only talks to the interfaces. The Makefile links the
modules `motor_$(MIXEER_MOTOR)`, `position_$(MIXEER_POSITION)`, ...; each
module reads its pins from `targets/$(BOARD)/<module>_params.h[pp]`.

Without a touch sensor, the loop detects hand movement once a fader drifts more
than 2 % from its target. The hand always wins: targets sent while a fader is
held are dropped.

## Continuous integration

[`.github/workflows/build.yml`](.github/workflows/build.yml) builds every
configuration listed in [`scripts/ci-build.sh`](scripts/ci-build.sh) on
each push and pull request, one job per board, inside the same `nix-shell`
you use locally. nixpkgs is pinned in [`nix/nixpkgs.nix`](nix/nixpkgs.nix),
so CI and local builds use identical toolchains. Run the same check locally:

```sh
nix-shell --run scripts/ci-build.sh                 # all boards
nix-shell --run 'scripts/ci-build.sh native64'      # one board
```

The same workflow validates the SDF device model in [`model/`](model/README.md).

A new `firmware/targets/<board>` must get entries in `CONFIGS` of
`scripts/ci-build.sh`, otherwise the CI run fails. The CI job list follows
`CONFIGS` automatically.

## Open items

- [ ] Touch sensing (CAP1188 / MPR121 / ...) as `modules/touch_<chip>`
- [ ] Mute LED driver (I2C expander / 74HC595 / touch IC LED outputs) as
      `modules/mute_leds_<chip>`
- [ ] Store calibration in flash
- [ ] Tune the controller on real faders
- [ ] Host protocol + Linux companion app
