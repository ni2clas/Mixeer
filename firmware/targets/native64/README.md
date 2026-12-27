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

Slots 6 and 7 have no simulated fader (`kConnected` in
`fader_sim_params.hpp`), so the first-boot detection has something to find:
slot 6 reads a steady 0 like a pulled-down input, slot 7 floats. native64's
flash is emulated in RAM, so every start is a first boot.
