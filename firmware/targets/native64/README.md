# Target: host simulation (`BOARD=native64`)

Runs the firmware as a Linux process. Motors, positions and touch are
simulated by `modules/fader_sim` (parameters in `fader_sim_params.hpp`).
Fader 1's motor is wired backwards on purpose, so calibration must detect it.

```sh
make -C firmware BOARD=native64 all term
> cal all
> set all 700
> sim touch 2 1
> sim move 2 300
```

Simulated layout: faders in slots 0..5, encoders in 6 and 7
(`MIXEER_ENCODERS ?= 6,7` in `target.mk`; `sim turn 6 5`, `sim press 7`).
Fader slots 4 and 5 are empty (`kConnected` in `fader_sim_params.hpp`), so
the first-boot detection has something to find: slot 4 reads a steady 0
like a pulled-down input, slot 5 floats. native64's
flash is emulated in RAM, so every start is a first boot.
