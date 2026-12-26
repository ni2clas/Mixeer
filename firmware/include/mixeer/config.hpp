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

/** Upper limit of the design: 8 faders on 4 DRV8833s */
inline constexpr unsigned kMaxFaders = 8;

/** Faders in this build (Makefile: MIXEER_FADERS) */
inline constexpr unsigned kNumFaders = MIXEER_FADERS;
static_assert(kNumFaders >= 1 && kNumFaders <= kMaxFaders,
              "MIXEER_FADERS must be in 1..8");

/** DRV8833s needed: each has two H-bridges, so it drives two faders.
 *  Fader 2k is on bridge A of chip k, fader 2k+1 on bridge B. */
inline constexpr unsigned kNumDrivers = (kNumFaders + 1) / 2;

/** Fader position scale used everywhere outside the ADC code */
inline constexpr uint16_t kPosMax = 1023;

/** Raw ADC full scale (all supported MCUs sample with 12 bit) */
inline constexpr uint16_t kAdcMax = 4095;

/** Motor duty full scale: -kDutyMax (down) .. +kDutyMax (up) */
inline constexpr int16_t kDutyMax = 1000;

} // namespace mixeer
