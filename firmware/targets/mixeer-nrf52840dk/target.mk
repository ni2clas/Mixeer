# nRF52840 DK with the Mixeer PWM pin map (riot-boards/mixeer-nrf52840dk),
# see README.md for the pin map
MIXEER_MOTOR    ?= drv8833
MIXEER_POSITION ?= adc

# Channel slots this board has pins for (see the README); the connected
# faders are detected on first boot
MIXEER_CHANNELS ?= 8
