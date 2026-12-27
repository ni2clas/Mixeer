# Host simulation: all hardware components are simulated (fader_sim)
MIXEER_MOTOR    ?= sim
MIXEER_POSITION ?= sim
MIXEER_TOUCH    ?= sim

# Link libstdc++ statically: as a shared library its constructors run before
# RIOT's native startup has resolved the real libc free(), which crashes at
# launch with recent glibc (cpu/native/syscalls.c).
LINKFLAGS += -static-libstdc++

# Fader slots this board has pins for (see the README); the connected ones
# are detected on first boot
MIXEER_FADERS ?= 8
