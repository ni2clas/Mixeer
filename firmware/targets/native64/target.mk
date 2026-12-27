# Host simulation: all hardware components are simulated (fader_sim)
MIXEER_MOTOR    ?= sim
MIXEER_POSITION ?= sim
MIXEER_TOUCH    ?= sim
MIXEER_ENCODER  ?= sim
MIXEER_DISPLAY  ?= sim

# Link libstdc++ statically: as a shared library its constructors run before
# RIOT's native startup has resolved the real libc free(), which crashes at
# launch with recent glibc (cpu/native/syscalls.c).
LINKFLAGS += -static-libstdc++

# Channel slots this board has pins for (see the README); the connected
# faders are detected on first boot
MIXEER_CHANNELS ?= 8

# Simulated layout: faders in slots 0..5 (4 and 5 empty, see
# fader_sim_params.hpp), encoders in 6 and 7. `make MIXEER_ENCODERS=` for
# faders only.
MIXEER_ENCODERS ?= 6,7
