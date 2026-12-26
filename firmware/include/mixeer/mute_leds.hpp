/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   1..8 mute indicator LEDs
 *
 * PLACEHOLDER: the LED driver (I2C expander, shift register or the touch
 * controller's LED outputs) is not chosen yet. The state is only stored.
 */

#pragma once

namespace mixeer::mute_leds {

/** Returns 0 or -errno */
int init();

void set(unsigned ch, bool on);
bool get(unsigned ch);

} // namespace mixeer::mute_leds
