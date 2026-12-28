# Seeed XIAO SAMD21 with two rotary encoders and two mute LEDs, see
# ../README.md for the wiring

# two channels, both encoders: no faders, so no motors, position inputs,
# calibration or storage
MIXEER_CHANNELS  ?= 2
MIXEER_ENCODERS  ?= 0,1
MIXEER_MOTOR     ?= none
MIXEER_POSITION  ?= none
MIXEER_MUTE_LEDS ?= gpio
MIXEER_STORAGE   ?= none
MIXEER_DISPLAY   ?= none

# flash with the shell's bossac (nixpkgs) instead of building RIOT's copy
ifneq (,$(shell command -v bossac 2>/dev/null))
  FLASHER ?= $(shell command -v bossac)
endif
