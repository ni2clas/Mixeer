/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Build-time configuration shared by all Mixeer modules
 */

#pragma once

#include <cstdint>

#ifndef MIXEER_FADERS
#  define MIXEER_FADERS 4
#endif

namespace mixeer {

/** Upper limit of the design */
inline constexpr unsigned kMaxFaders = 8;

/** Faders in this build (Makefile: MIXEER_FADERS) */
inline constexpr unsigned kNumFaders = MIXEER_FADERS;
static_assert(kNumFaders >= 1 && kNumFaders <= kMaxFaders,
              "MIXEER_FADERS must be in 1..8");

/** Fader position scale used everywhere outside the ADC code */
inline constexpr uint16_t kPosMax = 1023;

/** Full scale of position::read_raw() (12 bit, whatever the sensor) */
inline constexpr uint16_t kRawMax = 4095;

/** Motor duty full scale: -kDutyMax (down) .. +kDutyMax (up) */
inline constexpr int16_t kDutyMax = 1000;

} // namespace mixeer
