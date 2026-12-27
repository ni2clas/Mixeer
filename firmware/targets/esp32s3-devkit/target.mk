# ESP32-S3-DevKitC-1, see README.md for the pin map
# Motor: drv8833 (default) or riot (motor_riot_params.h, max 4 faders)
MIXEER_MOTOR    ?= drv8833
MIXEER_POSITION ?= adc

# ADC and PWM pins are #ifndef-guarded macros in RIOT's periph_conf.h
CFLAGS += -include $(MIXEER_TARGET_DIR)/periph_override.h

# motor_riot_params.h puts 4 motors on one motor_driver entry
CFLAGS += -DCONFIG_MOTOR_DRIVER_MAX=4

# Channel slots this board has pins for (see the README); the connected
# faders are detected on first boot
MIXEER_CHANNELS ?= 8

# Calibration storage (storage_flashpage): the smallest flashpage region,
# 64 KiB, instead of RIOT's default 512 KiB. It lies in front of the
# firmware, so reflashing the firmware keeps the calibration.
CONFIG_ESP_FLASHPAGE_CAPACITY_64K = 1
CFLAGS += -DCONFIG_ESP_FLASHPAGE_CAPACITY_64K=1
