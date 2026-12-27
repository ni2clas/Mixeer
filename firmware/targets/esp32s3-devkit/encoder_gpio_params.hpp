/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Rotary encoder pins of the ESP32-S3-DevKitC-1 (MIXEER_ENCODER=gpio)
 *
 * One entry per channel slot, used only for the slots in MIXEER_ENCODERS.
 * An encoder takes the pins of its slot's fader: A = wiper pin,
 * B = DRV8833 IN2 pin, push button = DRV8833 IN1 (PWM) pin. Encoder common
 * and the switch's other side go to GND.
 */

#pragma once

#include <array>

#include "encoder_gpio.hpp"

namespace mixeer::encoder_gpio {

/** Quadrature transitions per detent (EC11 with as many pulses as detents) */
inline constexpr unsigned kQuarters = 4;

inline constexpr std::array<Pins, 8> kEncoders = {{
    { GPIO1           , GPIO21          , GPIO11          , GPIO_IN_PU },   /* slot 0 */
    { GPIO2           , GPIO38          , GPIO12          , GPIO_IN_PU },   /* slot 1 */
    { GPIO3           , GPIO39          , GPIO13          , GPIO_IN_PU },   /* slot 2 */
    { GPIO4           , GPIO40          , GPIO14          , GPIO_IN_PU },   /* slot 3 */
    { GPIO5           , GPIO41          , GPIO15          , GPIO_IN_PU },   /* slot 4 */
    { GPIO6           , GPIO42          , GPIO16          , GPIO_IN_PU },   /* slot 5 */
    { GPIO7           , GPIO47          , GPIO17          , GPIO_IN_PU },   /* slot 6 */
    { GPIO10          , GPIO48          , GPIO18          , GPIO_IN_PU },   /* slot 7 */
}};

} // namespace mixeer::encoder_gpio
