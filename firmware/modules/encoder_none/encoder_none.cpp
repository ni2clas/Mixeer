/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   No rotary encoders (MIXEER_ENCODERS is empty)
 */

#include "mixeer/encoder.hpp"

namespace mixeer::encoder {

const char *name() { return "none"; }
int init() { return 0; }
int take_detents(unsigned) { return 0; }
bool pressed(unsigned) { return false; }

} // namespace mixeer::encoder
