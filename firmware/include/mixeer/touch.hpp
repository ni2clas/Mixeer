/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Component interface: touch sensing on the fader knobs
 *
 * Exactly one implementation is linked, chosen with MIXEER_TOUCH
 * (module touch_<name> in firmware/modules/):
 *
 *   none   no sensor (placeholder): the control loop then detects hand
 *          movement from position drift
 *   sim    simulated finger (BOARD=native64, `sim touch`)
 *
 * Candidates for real hardware: CAP1188 or MPR121 on I2C.
 */

#pragma once

namespace mixeer::touch {

/** Implementation name, for diagnostics */
const char *name();

/** Returns 0 or -errno */
int init();

/** True if this implementation really senses touch */
bool available();

/** True while a finger is on the knob of fader @p ch */
bool touched(unsigned ch);

} // namespace mixeer::touch
