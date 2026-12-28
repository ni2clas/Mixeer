# Component modules

Each hardware component has an interface in `include/mixeer/` and any
number of implementations here, one RIOT external module each, named
`<interface>_<impl>`. A build links exactly one implementation per
interface, picked at compile time:

| Interface | Make variable | Implementations |
|-----------|---------------|-----------------|
| [`motor.hpp`](../include/mixeer/motor.hpp) | `MIXEER_MOTOR` | `drv8833`, `riot` (RIOT `motor_driver`), `sim`, `none` (all channels encoders) |
| [`position.hpp`](../include/mixeer/position.hpp) | `MIXEER_POSITION` | `adc`, `sim`, `none` (all channels encoders) |
| [`encoder.hpp`](../include/mixeer/encoder.hpp) | `MIXEER_ENCODER` | `gpio` (EC11 on GPIO interrupts), `sim`; `none` when `MIXEER_ENCODERS` is empty |
| [`touch.hpp`](../include/mixeer/touch.hpp) | `MIXEER_TOUCH` | `none` (placeholder), `sim` |
| [`mute_leds.hpp`](../include/mixeer/mute_leds.hpp) | `MIXEER_MUTE_LEDS` | `gpio` (one LED per pin), `none` |
| [`storage.hpp`](../include/mixeer/storage.hpp) | `MIXEER_STORAGE` | `flashpage` (internal flash, default), `none` (calibrate on every boot) |
| [`link.hpp`](../include/mixeer/link.hpp) | `MIXEER_LINK` | `stdio` (COBS frames on the console, i.e. USB serial, shared with the shell) |
| [`display.hpp`](../include/mixeer/display.hpp) | `MIXEER_DISPLAY` | `ssd1306` (SSD1306 / SH1106 OLED on I2C), `none`, `sim` (shell command `screen`) |

`fader_sim` is no component itself: it holds the simulated physics that
`motor_sim`, `position_sim` and `touch_sim` share.

Defaults come from the target's `target.mk`; override them per build:

```sh
make -C firmware BOARD=esp32s3-devkit MIXEER_MOTOR=riot MIXEER_FADERS=4
```

## Adding an implementation

Example: a TB6612FNG motor driver as `MIXEER_MOTOR=tb6612`.

```
modules/motor_tb6612/
  Makefile            include $(RIOTBASE)/Makefile.base
  Makefile.dep        FEATURES_REQUIRED / USEMODULE it needs
  Makefile.include    only if it has public headers (see motor_drv8833)
  include/motor_tb6612.hpp   types used by the params header (optional)
  motor_tb6612.cpp    implements every function of mixeer/motor.hpp
```

- Pins and settings don't go into the module. They go into a params header
  in each target that supports it, `targets/<BOARD>/motor_tb6612_params.hpp`.
  Include it guarded, so unsupported targets get a clear message:

  ```cpp
  #if !__has_include("motor_tb6612_params.hpp")
  #  error "This target has no motor_tb6612_params.hpp: MIXEER_MOTOR=tb6612 is not supported here"
  #endif
  #include "motor_tb6612_params.hpp"
  ```

- Check that the params cover the build at compile time:
  `static_assert(kNumFaders <= kBridges.size(), "...")`.
- Shell commands specific to the module can be added with RIOT's
  `SHELL_COMMAND()` from a C file (see `fader_sim/sim_shell.c`).
- No more registration is needed: the module directory name is what
  `MIXEER_MOTOR=tb6612` looks for.

Driver for a chip RIOT already supports? Wrap the RIOT driver the way
`motor_riot` wraps `motor_driver`: the params header then holds RIOT's own
params struct.
