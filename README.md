# Mixeer

A 4-channel motorized fader controller built on [RIOT OS](https://riot-os.org)
in C++, paired with a companion app on a Linux host for setting channel
volume and mute.

## Getting started

```sh
git submodule update --init --depth 1      # RIOT 2026.10
nix-shell                                  # toolchains, flashing tools, python

# Run on the host (Ctrl+C to quit)
make -C firmware BOARD=native64 all term

# WeAct Black Pill STM32F411CE (default board)
make -C firmware                           # build
make -C firmware flash                     # DFU over USB (hold BOOT0, tap RESET)
make -C firmware term                      # serial console on /dev/ttyACM0
```

## Layout

```
shell.nix          dev environment
RIOT/              RIOT OS submodule, pinned to the 2026.10 release
firmware/
  Makefile         RIOT application (C++, BOARD ?= weact-f411ce)
  main.cpp         entry point
```
