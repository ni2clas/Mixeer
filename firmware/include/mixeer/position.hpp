/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Component interface: fader position sensing
 *
 * Exactly one implementation is linked, chosen with MIXEER_POSITION
 * (module position_<name> in firmware/modules/):
 *
 *   adc   wiper of the fader pot on an MCU ADC input (RIOT periph_adc)
 *   sim   simulated faders (BOARD=native64)
 *
 * Channel n is fader n, n < kNumChannels.
 */

#pragma once

#include <cstdint>

#include "mixeer/config.hpp"

namespace mixeer::position {

/** Implementation name, for diagnostics */
const char *name();

/** Set up kNumChannels channels; returns 0 or -errno */
int init();

/**
 * @brief   Unfiltered reading of fader @p ch, scaled to 0..kRawMax
 *
 * Needn't be linear or span the full range: the control loop filters it
 * and calibration maps the measured end stops to 0..kPosMax.
 */
uint16_t read_raw(unsigned ch);

} // namespace mixeer::position
