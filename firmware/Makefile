APPLICATION = mixeer

# --- target ---------------------------------------------------------------------
# Every supported board has a directory targets/$(BOARD)/ with a target.mk
# (component defaults, extra flags) and one params header per component it
# supports. See targets/README.md.
BOARD ?= esp32s3-devkit

# Number of motorized faders, 1..8 (each component checks its own limit)
MIXEER_FADERS ?= 4

RIOTBASE ?= $(CURDIR)/../RIOT

MIXEER_TARGET_DIR := $(CURDIR)/targets/$(BOARD)
ifeq (,$(wildcard $(MIXEER_TARGET_DIR)/target.mk))
  $(error BOARD=$(BOARD) is not supported: no targets/$(BOARD)/target.mk. \
          Supported: $(notdir $(patsubst %/,%,$(dir $(wildcard $(CURDIR)/targets/*/target.mk)))))
endif
include $(MIXEER_TARGET_DIR)/target.mk

# Project specific RIOT board definitions
EXTERNAL_BOARD_DIRS += $(CURDIR)/riot-boards

# --- components -----------------------------------------------------------------
# Each component interface (include/mixeer/<interface>.hpp) is implemented
# by exactly one module modules/<interface>_<impl>/, chosen here. target.mk
# sets the board's defaults; override on the command line, e.g.
#   make MIXEER_MOTOR=riot
MIXEER_MOTOR     ?= drv8833
MIXEER_POSITION  ?= adc
MIXEER_TOUCH     ?= none
MIXEER_MUTE_LEDS ?= none

EXTERNAL_MODULE_DIRS += $(CURDIR)/modules

# $(1): interface, $(2): implementation
define mixeer_component
  ifeq (,$$(wildcard $(CURDIR)/modules/$(1)_$(2)/Makefile))
    $$(error Unknown $(1) implementation '$(2)'. Available: \
             $$(patsubst $(1)_%,%,$$(notdir $$(wildcard $(CURDIR)/modules/$(1)_*))))
  endif
  USEMODULE += $(1)_$(2)
endef
$(eval $(call mixeer_component,motor,$(MIXEER_MOTOR)))
$(eval $(call mixeer_component,position,$(MIXEER_POSITION)))
$(eval $(call mixeer_component,touch,$(MIXEER_TOUCH)))
$(eval $(call mixeer_component,mute_leds,$(MIXEER_MUTE_LEDS)))

# Shared headers and the target's params headers are visible to all modules
INCLUDES += -I$(CURDIR)/include -I$(MIXEER_TARGET_DIR)
CFLAGS += -DMIXEER_FADERS=$(MIXEER_FADERS)

# --- C++ ------------------------------------------------------------------------
FEATURES_REQUIRED += cpp
FEATURES_REQUIRED += libstdcpp
CXXEXFLAGS += -std=c++17

# --- application modules ----------------------------------------------------------
USEMODULE += shell
USEMODULE += ztimer_usec
USEMODULE += ztimer_msec
USEMODULE += core_mbox

DEVELHELP ?= 1
QUIET ?= 1

include $(RIOTBASE)/Makefile.include
