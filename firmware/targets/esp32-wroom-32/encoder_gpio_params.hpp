/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Rotary encoder pins of the ESP32-DevKitC (WROOM-32) (MIXEER_ENCODER=gpio)
 *
 * One entry per channel slot, used only for the slots in MIXEER_ENCODERS.
 * An encoder takes the pins of its slot's fader: A = wiper pin,
 * B = DRV8833 IN2 pin, push button = DRV8833 IN1 (PWM) pin. Encoder common
 * and the switch's other side go to GND.
 *
 * GPIO34..39 are input only and have no internal pull-ups: encoders in
 * slots 0, 1, 4 and 5 need an external 10 kOhm pull-up from A to 3V3
 * (encoder modules such as the KY-040 have one on board).
 */

#pragma once

#include <array>

#include "encoder_gpio.hpp"

namespace mixeer::encoder_gpio {

/** Quadrature transitions per detent (EC11 with as many pulses as detents) */
inline constexpr unsigned kQuarters = 4;

inline constexpr std::array<Pins, 6> kEncoders = {{
    { GPIO34          , GPIO25          , GPIO4           , GPIO_IN    },   /* slot 0 */
    { GPIO35          , GPIO26          , GPIO16          , GPIO_IN    },   /* slot 1 */
    { GPIO32          , GPIO27          , GPIO17          , GPIO_IN_PU },   /* slot 2 */
    { GPIO33          , GPIO13          , GPIO18          , GPIO_IN_PU },   /* slot 3 */
    { GPIO36          , GPIO14          , GPIO19          , GPIO_IN    },   /* slot 4 */
    { GPIO39          , GPIO5           , GPIO23          , GPIO_IN    },   /* slot 5 */
}};

} // namespace mixeer::encoder_gpio
