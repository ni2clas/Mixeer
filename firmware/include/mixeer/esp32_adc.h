/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   ESP32x ADC setup, implemented in C
 *
 * RIOT's adc_arch.h for ESP32 can't be included from C++ (an inline helper
 * passes an int as gpio_num_t), so the call lives in esp32_adc.c.
 */

#pragma once

#include "periph/adc.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Set 12 dB attenuation: input range ~0..3.1 V instead of ~0..1.1 V */
void mixeer_esp32_adc_full_range(adc_t line);

#ifdef __cplusplus
}
#endif
