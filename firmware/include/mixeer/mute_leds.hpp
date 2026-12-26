/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Component interface: 1..8 mute indicator LEDs
 *
 * Exactly one implementation is linked, chosen with MIXEER_MUTE_LEDS
 * (module mute_leds_<name> in firmware/modules/):
 *
 *   none   no LEDs (placeholder): the state is only stored
 *
 * Candidates for real hardware: I2C GPIO expander, 74HC595, or the LED
 * outputs of the touch controller.
 */

#pragma once

namespace mixeer::mute_leds {

/** Implementation name, for diagnostics */
const char *name();

/** Returns 0 or -errno */
int init();

void set(unsigned ch, bool on);
bool get(unsigned ch);

} // namespace mixeer::mute_leds
