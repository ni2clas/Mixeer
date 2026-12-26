/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   touch_none: no touch sensor (placeholder)
 *
 * To add a sensor, create modules/touch_<chip>/ implementing
 * mixeer/touch.hpp and select it with MIXEER_TOUCH=<chip>.
 */

#include "mixeer/touch.hpp"

namespace mixeer::touch {

const char *name() { return "none"; }
int init() { return 0; }
bool available() { return false; }
bool touched(unsigned) { return false; }

} // namespace mixeer::touch
