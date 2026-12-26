/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   ESP32-S3-DevKitC-1: fader wipers on ADC1 (pins: periph_override.h)
 *
 * The ADC reads up to ~3.1 V at 12 dB attenuation, so the top millimetres
 * of a pot on 3V3 saturate. The calibration margin hides that.
 */

#pragma once

#include "position_adc.hpp"

namespace mixeer::adc {

/* ADC_LINE(n) = n-th entry of ADC_GPIOS in periph_override.h */
inline constexpr std::array<adc_t, 8> kWipers = {
    ADC_LINE(0), ADC_LINE(1), ADC_LINE(2), ADC_LINE(3),
    ADC_LINE(4), ADC_LINE(5), ADC_LINE(6), ADC_LINE(7),
};

inline constexpr adc_res_t kResolution = ADC_RES_12BIT;
inline constexpr unsigned kBits = 12;

inline void setup(adc_t line)
{
    position_adc_esp32_full_range(line);
}

} // namespace mixeer::adc
