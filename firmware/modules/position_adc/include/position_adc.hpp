/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   position_adc: helpers for the target's position_adc_params.hpp
 *
 * Wiring: pot ends to the ADC reference range (3V3 / GND), wiper to an ADC
 * input. The target's position_adc_params.hpp provides, in mixeer::adc:
 *
 *   kWipers      std::array<adc_t, N>, entry n is the wiper of fader n
 *   kResolution  adc_res_t passed to adc_sample()
 *   kBits        bits of kResolution (readings are scaled to 12 bit)
 *   setup(line)  board specific setup after adc_init(), may be empty
 */

#pragma once

#include "periph/adc.h"

#ifdef __cplusplus
#  include <array>    /* for the params headers */
#endif

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   ESP32x only: 12 dB attenuation, input range ~0..3.1 V
 *
 * Implemented in C (esp32.c): RIOT's adc_arch.h for ESP32 can't be
 * included from C++ (an inline helper passes an int as gpio_num_t).
 */
void position_adc_esp32_full_range(adc_t line);

#ifdef __cplusplus
}
#endif
