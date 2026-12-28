# Mixeer firmware for this example's hardware: the firmware in ../../firmware,
# built with the pin tables in target/ and the binaries in bin/.
#
#   make            build
#   make flash      flash (double-tap the reset pads if the XIAO doesn't
#                   enter its bootloader by itself)
#   make term       serial console / shell

MIXEER_FIRMWARE := $(abspath $(CURDIR)/../../firmware)

EXAMPLE_VARS := BOARD=seeeduino_xiao \
                MIXEER_TARGET_DIR=$(CURDIR)/target \
                BINDIRBASE=$(CURDIR)/bin

.DEFAULT_GOAL := all
%:
	$(MAKE) -C $(MIXEER_FIRMWARE) $(EXAMPLE_VARS) $@

all:
	$(MAKE) -C $(MIXEER_FIRMWARE) $(EXAMPLE_VARS) all
