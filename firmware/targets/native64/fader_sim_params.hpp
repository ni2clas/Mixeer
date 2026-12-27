/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   native64: parameters of the simulated faders (fader_sim)
 *
 * Numbers are guesses for an Adafruit 5466 on a DRV8833 at 5 V; tune them
 * against measurements once real hardware runs.
 */

#pragma once

#include <array>
#include <cstdint>

#include "mixeer/config.hpp"

namespace mixeer::sim {

/** Pot ends don't quite reach the ADC rails */
inline constexpr int32_t kEndLow = 120;
inline constexpr int32_t kEndHigh = 3980;

/** Raw counts per second at full duty (~0.3 s for the full 100 mm) */
inline constexpr int32_t kSpeed = 12000;

/** Below this duty the motor can't overcome friction. Measured on Adafruit
 *  5466 faders with a 5 V DRV8833 supply: 700 doesn't move them, 800 does. */
inline constexpr int32_t kStictionDuty = 780;

/** Motor + mechanics time constant */
inline constexpr int64_t kLagUs = 15000;

/** ADC noise, +- raw counts */
inline constexpr int32_t kNoise = 3;

/** Fader 1's motor is wired backwards, calibration must detect that */
/** Which fader slots have a fader, to exercise the detection: the first
 *  empty slot reads a steady 0 (like a pull-down), the next one floats
 *  (noise). Slots 6 and 7 are encoders by default (target.mk). */
inline constexpr std::array<bool, kMaxChannels> kConnected = {
    true, true, true, true, false, false, true, true,
};

/** Simulated floating ADC input: uniform noise in this range */
inline constexpr int32_t kFloatLow = 1200;
inline constexpr int32_t kFloatHigh = 2800;

inline constexpr std::array<bool, kMaxChannels> kInverted = {
    false, true, false, false, false, false, false, false,
};

} // namespace mixeer::sim
