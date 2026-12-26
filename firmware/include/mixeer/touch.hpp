/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Capacitive touch on the fader knobs (Adafruit 5466 touch pad)
 *
 * PLACEHOLDER: no touch controller is chosen yet (candidates: CAP1188,
 * MPR121 on the I2C bus). Until then touched() is always false and the
 * control loop falls back to detecting hand movement from position drift.
 * On BOARD=native64 the simulated finger (`sim touch`) is reported.
 */

#pragma once

namespace mixeer::touch {

/** Returns 0 or -errno */
int init();

/** True while a finger is on the knob of fader @p ch */
bool touched(unsigned ch);

/** False while init() installed no real sensor (placeholder) */
bool available();

} // namespace mixeer::touch
