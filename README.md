# Mixeer

A motorized fader controller built on [RIOT OS](https://riot-os.org) in C++17,
paired with a companion app on a Linux host for setting channel volume and
mute. The app lives in its own repository; this one holds the firmware and
the [protocol](docs/protocol.md) both sides follow.

- 1–8 channels, each a motorized fader or a rotary encoder, mixed freely:
  - motorized faders: [Adafruit 5466](https://www.adafruit.com/product/5466)
    (10 kΩ linear, 100 mm travel, 6–10 V DC motor that also runs at 5 V,
    capacitive touch pad on the slider)
  - EC11-style rotary encoders with push button (button = mute)
- TI DRV8833 dual H-bridges, one per two faders (up to 4 chips), or any
  H-bridge RIOT's `motor_driver` supports
- Capacitive touch on the knobs (**placeholder**, sensor not chosen yet)
- 1–8 mute LEDs: directly on GPIOs; a driver for many LEDs (expander,
  shift register) is not chosen yet
- 128×64 I²C OLED (SSD1306 or SH1106): startup animation, then the state
  of every channel
- Host protocol with CBOR messages, over USB serial for now (Bluetooth and
  IP later), with a Python test tool in [`tools/protocol/`](tools/protocol/README.md)

Boards and hardware components are interchangeable at compile time:

```sh
make -C firmware BOARD=<target> MIXEER_CHANNELS=<1..8> MIXEER_ENCODERS=<slots> \
     MIXEER_MOTOR=<drv8833|riot|sim> MIXEER_POSITION=<adc|sim> \
     MIXEER_ENCODER=<gpio|sim> MIXEER_TOUCH=<none|sim> \
     MIXEER_MUTE_LEDS=<none> MIXEER_STORAGE=<flashpage|none> \
     MIXEER_LINK=<stdio> MIXEER_DISPLAY=<ssd1306|none|sim>
```

Each target sets sensible defaults, so usually only `BOARD` is needed, plus
`MIXEER_ENCODERS` if there are encoders. `MIXEER_CHANNELS` (formerly
`MIXEER_FADERS`) is the number of channel *slots* and defaults to what the
board has pins for; see [Channels](#channels-faders-and-encoders). See [targets/](firmware/targets/README.md) and
[modules/](firmware/modules/README.md) for how to add boards and components.

## Getting started

```sh
nix-shell     # toolchains, esptool, openocd, ...; fetches RIOT 2026.10 on first run

make -C firmware BOARD=native64 all term                  # simulator, no hardware
make -C firmware BOARD=esp32s3-devkit flash term
make -C firmware BOARD=mixeer-nrf52840dk flash term
make -C firmware BOARD=esp32-wroom-32 flash term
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

## Channels: faders and encoders

Every channel slot holds a motorized fader or a rotary encoder. Faders are
the default; list the encoder slots at build time:

```sh
make -C firmware BOARD=esp32s3-devkit MIXEER_ENCODERS=4,5,6,7 flash   # 4 + 4
```

Both kinds have a value of 0–1023 and a mute state, so the companion app
treats them the same way:

| | Fader | Encoder |
|---|---|---|
| host sets the value | the motor moves the knob there | the value just changes (nothing to move) |
| user changes it | moving the knob reports `moved` | each detent changes it by 16 (64 detents for the full range), by 64 when spun fast, and reports `moved` |
| mute | not wired yet (mute buttons are an open item) | press the knob: toggles mute |
| detected automatically | yes, by the calibration | no: an encoder does nothing by itself, so its slots are always in use |

**Encoder wiring.** An encoder uses the three MCU pins of its slot's fader,
so mixing needs no extra pins and a slot can later change its kind:

| Encoder pin | Slot pin it uses |
|---|---|
| A | the fader's wiper (ADC) pin |
| B | DRV8833 IN2 pin |
| switch | DRV8833 IN1 (PWM) pin |
| C (common) and the switch's other side | GND |

A, B and the switch use the MCU's internal pull-ups, except on pins that
have none (ESP32 GPIO34–39: fit 10 kΩ to 3V3; boards like the KY-040 have
them). If an encoder counts the wrong way, swap A and B. The pin of every
slot is in the target's README.

The value an encoder had is not stored: after a reset it starts at 0 until
the host sets it.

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

The motor polarity and the pot orientation don't matter: calibration
learns both. Faders can go into any slots; unused slots can stay empty.
Optionally, a 100 kΩ–1 MΩ pull-down from each wiper input to GND makes an
empty slot read a steady 0, which is detected faster than a floating input.

## Calibration

Calibration drives a fader into both end stops and learns three things:
the raw ADC reading at each end and whether the motor is wired reversed.
It also tells whether a slot has a fader at all.

**First boot.** If nothing is stored, the firmware warns, waits 1.5 s and
calibrates every fader slot at once (all faders travel end to end, ~2 s;
encoder slots are left out):

1. *probe*: motor off for 50 ms. A noisy reading (more than 120 raw counts
   peak-peak) is an unconnected, floating input: **not connected**.
2. *sweep*: drive one way, then the other, each until the reading stops
   changing (an end stop). Hardly any movement: **not connected**. Movement
   but no clean stop at two ends 1000+ counts apart: **FAILED** (check the
   motor wiring and supply).
3. The result of all slots is stored in flash (`MIXEER_STORAGE=flashpage`,
   two alternating flash pages with a checksum, so a power cut while saving
   keeps the previous record).

Slots that aren't connected are ignored: no seeking, no hand movement
events. `motor` still works on them, for wiring checks.

**Every later boot** loads the stored calibration, without moving anything,
and checks for 64 ms that every stored fader reads like itself: steady, and
within its span plus 5 %. All slots are calibrated again automatically if

- nothing is stored (first boot, or after `cal forget`),
- the record is for another configuration (board, motor or position
  component, number of slots, which slots are encoders, or record layout),
  or
- a stored fader doesn't fit (removed, rewired, swapped with a pot of
  another span, wiper broken).

**How often is calibration needed?** Not periodically. What it measures
doesn't wear or drift noticeably: the pot's end readings are fixed by the
part and the wiring, and the motor direction by the wiring. The 1 % margin
calibration leaves at both ends absorbs small drift; it would only make a
fader reach 0 or 1023 a little before its end stop. Calibrate again when:

- the hardware changed: the boot check catches removed, rewired or swapped
  faders, but **not a fader added to an empty slot** (that can't be seen
  without moving it): run `cal all` after adding faders.
- the supply of the ESP32 changed noticeably: its ADC measures against an
  internal reference, not against 3V3, so a different 3V3 level (another
  regulator, battery) shifts every reading by the same factor.

Reflashing the firmware keeps the calibration on the ESP32 boards, whose
flashpage region lies outside the firmware image. On the nRF52840 DK it
uses the last two flash pages, which a full chip erase clears.

`cal <ch>` recalibrates one slot, `cal all` detects and recalibrates all
slots, and both store the result. `cal forget` erases the stored record, so
the next boot calibrates again.

### Motor drive

The DRV8833 has no enable pin, so the PWM goes straight onto IN1 and IN2 is a
plain GPIO. That needs only one PWM channel per motor, which is what makes 8
faders fit the ESP32-S3's 8 LEDC channels. Forward runs in fast decay and
reverse in slow decay, so torque differs a little between directions; the
position loop absorbs it.

## Bring-up shell

| Command | |
|---|---|
| `status` | kind, mute, mode, raw ADC, position, target, duty, touch, calibration of every channel |
| `set <ch\|all> <0..1023>` | move fader(s), set encoder value(s) |
| `mute <ch\|all> [0\|1]` | show / set mute |
| `motor <ch> <-1000..1000> [ms]` | raw motor drive, default 200 ms; check wiring with this first |
| `cal <ch\|all\|forget>` | calibrate and store (**faders move to both ends**); `all` also detects the connected faders; `forget` erases the stored calibration |
| `tune [kp_x16 kd duty_min deadband]` | show / change the position controller |
| `watch on\|off` | print `moved <ch> <pos>` while a fader is moved by hand or an encoder turned |
| `sim touch <ch> <0\|1>`, `sim move <ch> <pos>`, `sim turn <ch> <detents>`, `sim press <ch>` | native64 only (added by `fader_sim`): act as the user's hand |

On first boot the faders calibrate by themselves (see above). Suggested
checks on new hardware: `status` (which slots were found?), `motor 0 800 150`
(does it move fader 0?), `set 0 512`. If seeks stop short with
"target not reached", raise `duty_min`; if they overshoot, lower it or adjust
`kp_x16` / `kd`. Adafruit 5466 faders on a 5 V motor supply need about
duty 800-900 to move at all (less in the reverse direction), which is why
`duty_min` defaults to 850 and calibration drives at 900. Below that,
`motor` pulses do nothing.

## Screen

A 0.96" SSD1306 OLED module (128×64, I²C address 0x3C) on the board's first
I²C bus; 1.3" SH1106 modules work with `sh1106 = true` in a
`display_ssd1306_params.hpp` (see
[`display_ssd1306.hpp`](firmware/modules/display_ssd1306/include/display_ssd1306.hpp)).
Without a screen, the firmware notes "display: none" and runs as before.

| Module pin | ESP32-WROOM-32 | ESP32-S3 DevKit | nRF52840 DK |
|---|---|---|---|
| VCC | 3V3 | 3V3 | VDD |
| GND | GND | GND | GND |
| SCL | GPIO22 | GPIO9 | P0.27 |
| SDA | GPIO21 | GPIO8 | P0.26 |

On power-up the eight faders of a little mixer slide while the name drops
in (1.6 s). Then one column per channel slot:

- fader: track with the knob at its position; a tick marks the target while
  it moves there; dots beside the knob while a hand holds it
- encoder: level bar
- muted: label inverted, knob or bar hollow
- fader slot not in use: `-` nothing connected, `!` calibration failed,
  `?` not calibrated yet
- `USB` top right: a companion app is connected
- **HANDS OFF / CALIBRATING** while the faders calibrate, including the
  warning time before the automatic boot calibration

In the simulator, the shell command `screen` prints the picture.

## Examples

[`examples/`](examples/README.md) holds small builds on hardware of their
own, e.g. [two encoders and two mute LEDs on a XIAO SAMD21](examples/xiao-two-encoders/README.md).
They are the same firmware with their own pin tables.

## Companion app protocol

Mixeer and its companion app (separate repository) exchange CBOR messages,
specified in [docs/protocol.md](docs/protocol.md), the contract between the
two: the app reads the channel layout and
state, sets values and mute, calibrates, and gets a notification whenever a
fader is moved, an encoder turned or a button pressed.

Over USB the messages travel as COBS frames with a CRC on the board's
serial port, next to the shell: the shell keeps working in a terminal, and
the app ignores text. Once an app says `HELLO`, the device stops printing
prompts, echo and event lines; typing a line brings prompt and echo back
(`watch on` shows the events too).

[`tools/protocol/`](tools/protocol/README.md) holds a small Python
implementation of the host side, for testing only: the protocol tests run
it against the simulator, and `mixeerctl` exercises a device by hand.

```sh
tools/protocol/mixeerctl info                     # board, slots (default /dev/ttyUSB0)
tools/protocol/mixeerctl --port /dev/ttyACM0 state
tools/protocol/mixeerctl set 0 700
tools/protocol/mixeerctl monitor                  # moves, turns, presses
tools/protocol/mixeerctl --sim firmware/bin/native64/mixeer.elf state   # simulator
```

The transport is a component like the others (`MIXEER_LINK`, interface
[`link.hpp`](firmware/include/mixeer/link.hpp)); Bluetooth (NimBLE GATT) and
IP (UDP/CoAP) links can carry the same messages without the framing.

## Firmware structure

```
firmware/
  Makefile               BOARD, MIXEER_CHANNELS, MIXEER_ENCODERS, components
  main.cpp               startup
  channel_control.cpp    1 kHz loop over all channels; per fader a state
                         machine Idle / Seek / Manual / Direct / Calibrate
  shell_cmds.cpp         bring-up shell + event printer
  ui.cpp                 screen contents: startup animation, channels
  protocol.cpp           host protocol (docs/protocol.md): CBOR requests,
                         replies, notifications
  include/mixeer/        shared config + component interfaces:
                           motor.hpp  position.hpp  encoder.hpp  touch.hpp
                           mute_leds.hpp  storage.hpp  link.hpp  display.hpp
                         slots.h: channel slot layout, also for C board configs
  modules/               component implementations, one RIOT module each:
    motor_drv8833/         TI DRV8833 (PWM on IN1, GPIO on IN2)
    motor_riot/            RIOT motor_driver (L298N, L293D, TB6612, ...)
    motor_none/ position_none/  no faders (all channels encoders)
    position_adc/          pot wiper on an MCU ADC input
    encoder_gpio/          EC11 encoders on GPIO interrupts
    encoder_none/          no encoders (MIXEER_ENCODERS empty)
    touch_none/            PLACEHOLDER: no touch sensor
    mute_leds_gpio/        one mute LED per GPIO
    mute_leds_none/        no LEDs: stores the LED state only
    storage_flashpage/     calibration in internal flash (periph_flashpage)
    storage_none/          no persistence: calibrate on every boot
    display_ssd1306/       SSD1306 / SH1106 OLED on I2C
    display_none/          no screen
    link_stdio/            protocol frames on the console (USB serial),
                           shared with the shell
    fader_sim/ + motor_sim/ position_sim/ touch_sim/ encoder_sim/
    display_sim/
                           simulator (native64)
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

The same workflow validates the SDF device model in [`model/`](model/README.md)
and runs the protocol tests ([`tools/protocol/tests`](tools/protocol/tests)) against the
native64 simulator:

```sh
nix-shell --run 'make -C firmware BOARD=native64 all && cd tools/protocol && pytest'
```

A new `firmware/targets/<board>` must get entries in `CONFIGS` of
`scripts/ci-build.sh`, otherwise the CI run fails. The CI job list follows
`CONFIGS` automatically.

## Open items

- [ ] Touch sensing (CAP1188 / MPR121 / ...) as `modules/touch_<chip>`
- [ ] Mute LED driver (I2C expander / 74HC595 / touch IC LED outputs) as
      `modules/mute_leds_<chip>`
- [x] Store calibration in flash
- [ ] Runtime self-check: recalibrate a fader whose seeks keep failing or
      that moves the wrong way
- [ ] Store the controller tuning (`tune`) too
- [ ] Mute buttons for fader channels
- [ ] More than 8 channels, e.g. several boards linked together
- [ ] Tune the controller on real faders
- [x] Host protocol over USB serial
- [ ] Linux companion app, in its own repository (volume per application /
      sink, e.g. PipeWire)
- [ ] Bluetooth (NimBLE GATT) and IP (UDP / CoAP) links
- [ ] Protocol messages for tuning and per-channel names
