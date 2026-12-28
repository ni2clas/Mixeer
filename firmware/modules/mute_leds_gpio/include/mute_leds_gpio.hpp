/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Settings of the mute_leds_gpio module
 *
 * The target provides mute_leds_gpio_params.hpp with one entry per channel
 * slot: `constexpr std::array<mute_leds_gpio::Led, N> kLeds`.
 */

#pragma once

#include "periph/gpio.h"

namespace mixeer::mute_leds_gpio {

struct Led {
    gpio_t pin;
    bool active_low;    /**< LED lights when the pin is low (to 3V3) */
};

} // namespace mixeer::mute_leds_gpio
