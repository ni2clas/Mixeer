APPLICATION = mixeer

# --- target ---------------------------------------------------------------------
# Every supported board has a directory targets/$(BOARD)/ with a target.mk
# (component defaults, extra flags) and one params header per component it
# supports. See targets/README.md.
BOARD ?= esp32s3-devkit

RIOTBASE ?= $(CURDIR)/../RIOT

# An example with its own hardware brings its own target directory
# (examples/*/target, passed as MIXEER_TARGET_DIR by its Makefile).
MIXEER_TARGET_DIR ?= $(CURDIR)/targets/$(BOARD)
ifeq (,$(wildcard $(MIXEER_TARGET_DIR)/target.mk))
  $(error BOARD=$(BOARD) is not supported: no $(MIXEER_TARGET_DIR)/target.mk. \
          Supported: $(notdir $(patsubst %/,%,$(dir $(wildcard $(CURDIR)/targets/*/target.mk)))))
endif
# MIXEER_FADERS is the old name of MIXEER_CHANNELS (before target.mk sets
# the board's default)
ifneq (,$(MIXEER_FADERS))
  MIXEER_CHANNELS ?= $(MIXEER_FADERS)
endif
include $(MIXEER_TARGET_DIR)/target.mk

# Channel slots, 1..8. Each holds a motorized fader or a rotary encoder.
# target.mk sets the board's capacity; which fader slots are connected is
# detected by the calibration on first boot.
MIXEER_CHANNELS ?= 4

# Slots that hold a rotary encoder instead of a fader, e.g. 4,5,6,7 or
# "4 5 6 7". Encoders use the pins of their slot (see the target README).
MIXEER_ENCODERS ?=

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
MIXEER_STORAGE   ?= flashpage
# transport to the companion app (docs/protocol.md)
MIXEER_LINK      ?= stdio
# 128x64 screen: ssd1306 (also SH1106 via its params), none
MIXEER_DISPLAY   ?= ssd1306
# rotary encoders; "none" when MIXEER_ENCODERS is empty
MIXEER_ENCODER   ?= gpio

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
$(eval $(call mixeer_component,storage,$(MIXEER_STORAGE)))
$(eval $(call mixeer_component,link,$(MIXEER_LINK)))
$(eval $(call mixeer_component,display,$(MIXEER_DISPLAY)))

# --- channel layout ---------------------------------------------------------------
mixeer_comma := ,
mixeer_slots := 0 1 2 3 4 5 6 7
mixeer_encoders := $(sort $(subst $(mixeer_comma), ,$(MIXEER_ENCODERS)))
$(foreach e,$(mixeer_encoders),\
  $(if $(filter $(e),$(wordlist 1,$(MIXEER_CHANNELS),$(mixeer_slots))),,\
    $(error MIXEER_ENCODERS: '$(e)' is not a slot 0..$(words $(wordlist 2,$(MIXEER_CHANNELS),$(mixeer_slots))))))
ifeq (,$(mixeer_encoders))
  MIXEER_ENCODER := none
endif
$(eval $(call mixeer_component,encoder,$(MIXEER_ENCODER)))
mixeer_encoder_mask := $(shell echo $$(( 0 $(foreach e,$(mixeer_encoders),| (1 << $(e))) )))
CFLAGS += -DMIXEER_ENCODER_MASK=$(mixeer_encoder_mask)
CFLAGS += $(foreach s,$(mixeer_slots),-DMIXEER_ENCODER_$(s)=$(if $(filter $(s),$(mixeer_encoders)),1,0))

# Shared headers and the target's params headers are visible to all modules
INCLUDES += -I$(CURDIR)/include -I$(MIXEER_TARGET_DIR)
CFLAGS += -DMIXEER_CHANNELS=$(MIXEER_CHANNELS)

# --- C++ ------------------------------------------------------------------------
FEATURES_REQUIRED += cpp
FEATURES_REQUIRED += libstdcpp
CXXEXFLAGS += -std=c++17

# --- application modules ----------------------------------------------------------
USEMODULE += shell
USEMODULE += ztimer_usec
USEMODULE += ztimer_msec
USEMODULE += core_mbox
USEMODULE += checksum
USEPKG += nanocbor

DEVELHELP ?= 1
QUIET ?= 1

include $(RIOTBASE)/Makefile.include
