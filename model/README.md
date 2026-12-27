# Device model

[`mixeer.sdf.json`](mixeer.sdf.json) describes the Mixeer device in the
[Semantic Definition Format (SDF), RFC 9880](https://www.rfc-editor.org/rfc/rfc9880.html):
what it offers to a companion app, independent of the transport (serial
shell today, maybe USB or BLE later).

## Structure

```
sdfThing Mixeer
├── sdfProperty  channelCount, slotCount, board, components,
│                touchSensing, motorFault, tuning
├── sdfAction    calibrateAll, forgetCalibration
├── sdfEvent     motorFault, autoCalibration, calibrationStored
└── sdfObject channel          (array, minItems 1, maxItems 8)
    ├── sdfProperty  position, target, mode, touched, mute,
    │                motorDuty, rawPosition, calibration
    ├── sdfAction    calibrate, driveMotor
    └── sdfEvent     moved, seekTimeout, calibrationDone,
                     calibrationFailed, notConnected
sdfData  faderPosition (0-1023), rawReading (0-4095),
         motorDuty (-1000-1000 per mille), controllerTuning
```

The channel object is an SDF array: each of the `MIXEER_FADERS` fader
slots (fader, touch sensor and mute indicator) has the same affordances,
indexed from 0. Which slots have a fader is detected by calibration. Shared value ranges are defined once in `sdfData` and referenced
with `sdfRef`, matching the constants in `firmware/include/mixeer/config.hpp`.

How it maps to the firmware:

| Model | Firmware |
|---|---|
| `position`, `target` | `faders::status()`, `faders::set_target()`, shell `set` |
| `mode` | `faders::Mode` |
| `calibrate`, `calibration` | `faders::calibrate()`, shell `cal <ch>` |
| `calibrateAll`, `forgetCalibration` | `faders::calibrate_all()`, `faders::forget()`, shell `cal all` / `cal forget` |
| `channelCount`, `slotCount` | `faders::count()`, `kNumFaders` |
| `driveMotor` | `faders::drive_direct()`, shell `motor` |
| `tuning` | `faders::tuning()`, `set_tuning()`, shell `tune` |
| events | `faders::Event` (`Moved`, `SeekTimeout`, `CalDone`, `CalFailed`, `CalAbsent`, `AutoCal`, `CalSaved`, `DriverFault`) |
| `mute` | `mute_leds::set()` (no implementation yet) |
| `touched` | `touch::touched()` (placeholder) |

When the firmware changes what it exposes, change the model with it and
bump `info.version` / `info.modified`.

## Validation

```sh
nix-shell --run model/validate.sh
```

checks every `*.sdf.json` here against the CDDL grammar of RFC 9880
(Appendix A) with the [`cddl`](https://rubygems.org/gems/cddl) tool. It uses
the strict *validation syntax*, so unknown qualities such as a misspelled
`writeable` are errors. The RFC is downloaded once into `model/.cache/`.
CI runs the same check.
