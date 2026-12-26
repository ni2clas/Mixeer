# Target: host simulation (`BOARD=native64`)

Runs the firmware as a Linux process. Motors, positions and touch are
simulated by `modules/fader_sim` (parameters in `fader_sim_params.hpp`).
Fader 1's motor is wired backwards on purpose, so calibration must detect it.

```sh
make -C firmware BOARD=native64 MIXEER_FADERS=8 all term
> cal all
> set all 700
> sim touch 2 1
> sim move 2 300
```
