/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   nRF52840 DK: fader wipers on AIN0..7
 *
 * The SAADC measures up to 3.6 V (VDD = 3.0 V on the DK), so the pot covers
 * ~5/6 of the raw range. Calibration takes care of that.
 */

#pragma once

#include "position_adc.hpp"

namespace mixeer::adc {

inline constexpr std::array<adc_t, 8> kWipers = {
    NRF52_AIN0, NRF52_AIN1, NRF52_AIN2, NRF52_AIN3,
    NRF52_AIN4, NRF52_AIN5, NRF52_AIN6, NRF52_AIN7,
};

inline constexpr adc_res_t kResolution = ADC_RES_12BIT;
inline constexpr unsigned kBits = 12;

inline void setup(adc_t) {}

} // namespace mixeer::adc
