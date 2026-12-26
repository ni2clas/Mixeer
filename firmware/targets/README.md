# Targets

One directory per supported `BOARD`. It is all the firmware needs to know
about a board:

| File | Purpose |
|------|---------|
| `target.mk` | **required**. Default components (`MIXEER_MOTOR ?= ...`) and extra build flags |
| `<module>_params.h[pp]` | pins and settings for one component implementation, e.g. `motor_drv8833_params.hpp`, `position_adc_params.hpp` |
| `periph_override.h` | optional, ESP32x: override RIOT's `#ifndef`-guarded peripheral pins (force-included by `target.mk`) |
| `README.md` | pin table and wiring notes |

A target supports exactly the components it has params for. Selecting
another one stops the build with
`This target has no <module>_params.h...`.

## Adding a board

1. RIOT supports the board: create `targets/<riot-board-name>/`.
   RIOT doesn't, or its peripheral pins can't be overridden: add a board
   definition in `riot-boards/<name>/` (see `mixeer-nrf52840dk`) and use that name.
2. Write `target.mk` and the params headers of the components you use (copy
   from a similar target).
3. Build: `make -C firmware BOARD=<name> MIXEER_FADERS=<n>`. Each component
   checks at compile time that its params cover `MIXEER_FADERS`.
