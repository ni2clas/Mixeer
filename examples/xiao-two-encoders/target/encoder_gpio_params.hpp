/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Encoder pins of the XIAO SAMD21 example
 *
 * Every pin needs its own external interrupt line (EXTINT) of the SAMD21:
 * D4 (PA08) has none, D5 (PA09) and D7 (PB09) share line 9. The six pins
 * below use lines 2, 4, 10, 7, 5 and 6.
 */

#pragma once

#include <array>

#include "encoder_gpio.hpp"

namespace mixeer::encoder_gpio {

inline constexpr unsigned kQuarters = 4;   /* EC11: 4 quarter steps per detent */

/* const, not constexpr: GPIO_PIN() is a pointer cast on SAM0 */
inline const std::array<Pins, 2> kEncoders = {{
    /*  A                  B                  push button        A input mode */
    { GPIO_PIN(PA, 2),  GPIO_PIN(PA, 4),  GPIO_PIN(PA, 10), GPIO_IN_PU },  /* ch 0: D0 D1 D2 */
    { GPIO_PIN(PA, 7),  GPIO_PIN(PA, 5),  GPIO_PIN(PA, 6),  GPIO_IN_PU },  /* ch 1: D8 D9 D10 */
}};

} // namespace mixeer::encoder_gpio
