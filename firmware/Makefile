APPLICATION = mixeer

# Supported targets (pin maps in pinmaps/$(BOARD)/):
#   esp32s3-devkit     ESP32-S3-DevKitC-1, up to 8 faders (default)
#   mixeer-nrf52840dk  nRF52840 DK with Mixeer PWM pins, up to 8 faders
#   esp32-wroom-32     ESP32-DevKitC (WROOM-32), up to 6 faders
#   native64           host simulation, no hardware
BOARD ?= esp32s3-devkit

# Number of motorized faders, 1..8. Every two faders share one DRV8833.
MIXEER_FADERS ?= 4

RIOTBASE ?= $(CURDIR)/../RIOT

# Project specific RIOT board definitions (boards/<name>)
EXTERNAL_BOARD_DIRS += $(CURDIR)/boards

PINMAP_DIR := $(CURDIR)/pinmaps/$(BOARD)
ifeq (,$(wildcard $(PINMAP_DIR)/mixeer_board.hpp))
  $(error No pin map for BOARD=$(BOARD): create pinmaps/$(BOARD)/mixeer_board.hpp)
endif
INCLUDES += -I$(CURDIR)/include -I$(PINMAP_DIR)

# Boards whose peripheral pins are set by #ifndef-guarded macros (ESP32x)
# get them overridden before RIOT's periph_conf.h is read.
ifneq (,$(wildcard $(PINMAP_DIR)/periph_override.h))
  CFLAGS += -include $(PINMAP_DIR)/periph_override.h
endif

CFLAGS += -DMIXEER_FADERS=$(MIXEER_FADERS)

# --- C++ ------------------------------------------------------------------------
FEATURES_REQUIRED += cpp
FEATURES_REQUIRED += libstdcpp
CXXEXFLAGS += -std=c++17

# --- modules --------------------------------------------------------------------
USEMODULE += shell
USEMODULE += ztimer_usec
USEMODULE += ztimer_msec
USEMODULE += core_mbox

ifneq (,$(filter native native64,$(BOARD)))
  CFLAGS += -DMIXEER_SIM=1
  # Link libstdc++ statically: as a shared library its constructors run
  # before RIOT's native startup has resolved the real libc free(), which
  # crashes at launch with recent glibc (cpu/native/syscalls.c).
  LINKFLAGS += -static-libstdc++
else
  FEATURES_REQUIRED += periph_adc
  FEATURES_REQUIRED += periph_pwm
  FEATURES_REQUIRED += periph_gpio
endif

DEVELHELP ?= 1
QUIET ?= 1

include $(RIOTBASE)/Makefile.include
