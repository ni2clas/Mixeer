APPLICATION = mixeer

# Default target: WeAct Black Pill (STM32F411CE).
# Use BOARD=native64 to run on the host.
BOARD ?= weact-f411ce

RIOTBASE ?= $(CURDIR)/../RIOT

# C++ support, including the C++ standard library
FEATURES_REQUIRED += cpp
FEATURES_REQUIRED += libstdcpp

# native: link libstdc++ statically. As a shared library its constructors run
# before RIOT's native startup has resolved the real libc free(), which
# crashes at launch with recent glibc (cpu/native/syscalls.c).
ifneq (,$(filter native native64,$(BOARD)))
  LINKFLAGS += -static-libstdc++
endif

DEVELHELP ?= 1
QUIET ?= 1

include $(RIOTBASE)/Makefile.include
