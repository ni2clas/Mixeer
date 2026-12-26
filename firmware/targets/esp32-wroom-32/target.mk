# ESP32-DevKitC (WROOM-32), see README.md for the pin map
MIXEER_MOTOR    ?= drv8833
MIXEER_POSITION ?= adc

# ADC and PWM pins are #ifndef-guarded macros in RIOT's periph_conf.h
CFLAGS += -include $(MIXEER_TARGET_DIR)/periph_override.h
