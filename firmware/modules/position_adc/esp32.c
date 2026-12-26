/*
 * SPDX-License-Identifier: Apache-2.0
 */

#ifdef CPU_ESP32

#include "adc_arch.h"

#include "position_adc.hpp"

void position_adc_esp32_full_range(adc_t line)
{
    adc_set_attenuation(line, ADC_ATTEN_DB_12);
}

#else
typedef int position_adc_esp32_unused; /* avoid an empty translation unit */
#endif
