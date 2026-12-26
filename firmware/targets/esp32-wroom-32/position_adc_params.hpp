/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   ESP32-DevKitC (WROOM-32): fader wipers on ADC1 (pins: periph_override.h)
 *
 * The ESP32 ADC is nonlinear above ~2.5 V at 12 dB attenuation. The
 * calibration margin hides the saturated top end; linearity correction
 * can come later.
 */

#pragma once

#include "position_adc.hpp"

namespace mixeer::adc {

/* ADC_LINE(n) = n-th entry of ADC_GPIOS in periph_override.h */
inline constexpr std::array<adc_t, 6> kWipers = {
    ADC_LINE(0), ADC_LINE(1), ADC_LINE(2), ADC_LINE(3), ADC_LINE(4), ADC_LINE(5),
};

inline constexpr adc_res_t kResolution = ADC_RES_12BIT;
inline constexpr unsigned kBits = 12;

inline void setup(adc_t line)
{
    position_adc_esp32_full_range(line);
}

} // namespace mixeer::adc
