# Two encoders on a Seeed XIAO SAMD21

The smallest Mixeer: two channels, each an EC11 rotary encoder with push
button, each with a mute LED. USB is the only connection: power, the
companion app ([protocol](../../docs/protocol.md)) and the shell.

- turn an encoder: channel value 0..1023, 16 per detent, faster when spun
- press it: toggles the channel's mute, its LED shows it

No faders, so no motors, no calibration and nothing stored in flash.

Tested on hardware (2026-12-28): both encoders in both directions
(clockwise = up) with the speed-up when spun, both push buttons toggling
mute, both LEDs, and the protocol over USB.

## Parts

- Seeed Studio XIAO SAMD21 (RIOT board `seeeduino_xiao`)
- 2 × EC11 rotary encoder with push switch (bare, or a KY-040 style board)
- 2 × LED (red, yellow or orange), 2 × 1 kΩ resistor

## Wiring

| XIAO pin | SAMD21 | Connects to |
|---|---|---|
| D0  | PA02 | encoder 0 A |
| D1  | PA04 | encoder 0 B |
| D2  | PA10 | encoder 0 push switch |
| D8  | PA07 | encoder 1 A |
| D9  | PA05 | encoder 1 B |
| D10 | PA06 | encoder 1 push switch |
| D3  | PA11 | LED 0 anode, cathode through 1 kΩ to GND |
| D6  | PB08 | LED 1 anode, cathode through 1 kΩ to GND |
| GND | | encoder common (C) and the other switch pin of both encoders |

RIOT drives the pins at the SAMD21's normal drive strength, specified for
about 2 mA when driving high. Size the resistor for 1–2 mA, plenty for an
indicator: (3.3 V − LED forward voltage) / current, so 680 Ω – 1 kΩ for
red, yellow, orange and yellow-green LEDs (about 2 V). Blue, white and true
green LEDs (about 3 V) light only dimly at 3.3 V.

The pins use the SAMD21's internal pull-ups, so a bare encoder needs nothing
else. On a KY-040 board connect CLK = A, DT = B, SW = switch, + = 3V3,
GND = GND. If an encoder counts the wrong way, swap its A and B.

D4/D5 (I2C) and D7 stay free, e.g. for a screen. The encoder pins can't be
moved freely: each needs its own external interrupt line, and D4 (PA08) has
none while D5 and D7 share one. The pin tables are in
[`target/`](target).

## Build and flash

In the repository's dev shell:

```sh
make -C examples/xiao-two-encoders              # build
make -C examples/xiao-two-encoders flash        # flash over USB (bossac)
make -C examples/xiao-two-encoders term         # shell
```

If flashing doesn't find the board, short the RST pads twice quickly: the
orange LED pulses while the bootloader runs, then flash again. The board
appears as `/dev/ttyACM0` (`PORT=` selects another one).

## Try it

In the shell (`make term`):

```
> status
> mute 0 1          # LED 0 on
> set 1 512         # set encoder 1's value
```

or with the protocol test tool from the repository root:

```sh
tools/protocol/mixeerctl --port /dev/ttyACM0 info
tools/protocol/mixeerctl --port /dev/ttyACM0 monitor    # turn and press
```
