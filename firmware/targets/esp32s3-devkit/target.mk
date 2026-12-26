# ESP32-S3-DevKitC-1, see README.md for the pin map
# Motor: drv8833 (default) or riot (motor_riot_params.h, max 4 faders)
MIXEER_MOTOR    ?= drv8833
MIXEER_POSITION ?= adc

# ADC and PWM pins are #ifndef-guarded macros in RIOT's periph_conf.h
CFLAGS += -include $(MIXEER_TARGET_DIR)/periph_override.h

# motor_riot_params.h puts 4 motors on one motor_driver entry
CFLAGS += -DCONFIG_MOTOR_DRIVER_MAX=4
