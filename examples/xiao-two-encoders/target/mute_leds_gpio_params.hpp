/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Mute LED pins of the XIAO SAMD21 example
 */

#pragma once

#include <array>

#include "mute_leds_gpio.hpp"

namespace mixeer::mute_leds_gpio {

/* const, not constexpr: GPIO_PIN() is a pointer cast on SAM0 */
inline const std::array<Led, 2> kLeds = {{
    { GPIO_PIN(PA, 11), false },   /* ch 0: D3, LED + resistor to GND */
    { GPIO_PIN(PB, 8),  false },   /* ch 1: D6, LED + resistor to GND */
}};

} // namespace mixeer::mute_leds_gpio
