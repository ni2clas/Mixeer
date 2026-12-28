/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   No fader position inputs: for builds whose channels are all
 *          encoders
 */

#include "mixeer/position.hpp"

namespace mixeer::position {

static_assert(kNumFaderSlots == 0,
              "MIXEER_POSITION=none: every channel slot must be an encoder (MIXEER_ENCODERS)");

const char *name() { return "none"; }

int init() { return 0; }

uint16_t read_raw(unsigned) { return 0; }

} // namespace mixeer::position
