/*
 * SPDX-License-Identifier: Apache-2.0
 */

#ifdef CPU_ESP32

#include "adc_arch.h"

#include "mixeer/esp32_adc.h"

void mixeer_esp32_adc_full_range(adc_t line)
{
    adc_set_attenuation(line, ADC_ATTEN_DB_12);
}

#else
typedef int mixeer_esp32_adc_unused; /* avoid an empty translation unit */
#endif
