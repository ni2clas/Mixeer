/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   No motor drivers: for builds whose channels are all encoders
 */

#include "mixeer/motor.hpp"

namespace mixeer::motor {

static_assert(kNumFaderSlots == 0,
              "MIXEER_MOTOR=none: every channel slot must be an encoder (MIXEER_ENCODERS)");

const char *name() { return "none"; }

int init() { return 0; }

void drive(unsigned, int16_t) {}

void enable(bool) {}

bool fault() { return false; }

} // namespace mixeer::motor
