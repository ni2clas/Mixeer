/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Build-time configuration shared by all Mixeer modules
 */

#pragma once

#include <cstdint>

#include "mixeer/slots.h"

namespace mixeer {

inline constexpr unsigned kMaxChannels = 8;

/** Channel slots of this build (MIXEER_CHANNELS) */
inline constexpr unsigned kNumChannels = MIXEER_CHANNELS;
static_assert(kNumChannels >= 1 && kNumChannels <= kMaxChannels,
              "MIXEER_CHANNELS must be in 1..8");

/** Slots that hold a rotary encoder (MIXEER_ENCODERS); all others a fader */
inline constexpr uint32_t kEncoderMask = MIXEER_ENCODER_MASK;
static_assert((kEncoderMask >> kNumChannels) == 0,
              "MIXEER_ENCODERS names a slot >= MIXEER_CHANNELS");

constexpr bool is_encoder(unsigned ch) { return (kEncoderMask >> ch) & 1; }
constexpr bool is_fader(unsigned ch) { return ch < kNumChannels && !is_encoder(ch); }

/** Number of fader / encoder slots */
inline constexpr unsigned kNumEncoders = __builtin_popcount(kEncoderMask);
inline constexpr unsigned kNumFaderSlots = kNumChannels - kNumEncoders;

inline constexpr uint16_t kPosMax = 1023;

/** Full scale of position::read_raw() (12 bit, whatever the sensor) */
inline constexpr uint16_t kRawMax = 4095;

/** Motor duty full scale: -kDutyMax (down) .. +kDutyMax (up) */
inline constexpr int16_t kDutyMax = 1000;

} // namespace mixeer
