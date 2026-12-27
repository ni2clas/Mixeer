/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Rotary encoder pins of the nRF52840 DK (MIXEER_ENCODER=gpio)
 *
 * One entry per channel slot, used only for the slots in MIXEER_ENCODERS.
 * An encoder takes the pins of its slot's fader: A = wiper pin,
 * B = DRV8833 IN2 pin, push button = DRV8833 IN1 (PWM) pin. Encoder common
 * and the switch's other side go to GND.
 *
 * The wiper pins AIN0..AIN7 are P0.02..P0.05 and P0.28..P0.31. The PWM
 * configuration (riot-boards/mixeer-nrf52840dk) leaves the IN1 pin of an
 * encoder slot out, so the button can use it.
 */

#pragma once

#include <array>

#include "encoder_gpio.hpp"

namespace mixeer::encoder_gpio {

/** Quadrature transitions per detent (EC11 with as many pulses as detents) */
inline constexpr unsigned kQuarters = 4;

inline constexpr std::array<Pins, 8> kEncoders = {{
    { GPIO_PIN(0, 2)  , GPIO_PIN(1, 10) , GPIO_PIN(1, 1)  , GPIO_IN_PU },   /* slot 0 */
    { GPIO_PIN(0, 3)  , GPIO_PIN(1, 11) , GPIO_PIN(1, 2)  , GPIO_IN_PU },   /* slot 1 */
    { GPIO_PIN(0, 4)  , GPIO_PIN(1, 12) , GPIO_PIN(1, 3)  , GPIO_IN_PU },   /* slot 2 */
    { GPIO_PIN(0, 5)  , GPIO_PIN(1, 13) , GPIO_PIN(1, 4)  , GPIO_IN_PU },   /* slot 3 */
    { GPIO_PIN(0, 28) , GPIO_PIN(1, 14) , GPIO_PIN(1, 5)  , GPIO_IN_PU },   /* slot 4 */
    { GPIO_PIN(0, 29) , GPIO_PIN(1, 15) , GPIO_PIN(1, 6)  , GPIO_IN_PU },   /* slot 5 */
    { GPIO_PIN(0, 30) , GPIO_PIN(1, 9)  , GPIO_PIN(1, 7)  , GPIO_IN_PU },   /* slot 6 */
    { GPIO_PIN(0, 31) , GPIO_PIN(1, 0)  , GPIO_PIN(1, 8)  , GPIO_IN_PU },   /* slot 7 */
}};

} // namespace mixeer::encoder_gpio
