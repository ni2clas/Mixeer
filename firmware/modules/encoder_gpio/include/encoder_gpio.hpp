/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Types for the target's encoder_gpio_params.hpp
 */

#pragma once

#ifdef __cplusplus
#include <cstdint>

#include "periph/gpio.h"

namespace mixeer::encoder_gpio {

/** Pins of one encoder slot. A, B and the switch are contacts to GND
 *  (common pin of the encoder on GND); B and the switch use the internal
 *  pull-ups. */
struct Pins {
    gpio_t a;
    gpio_t b;
    gpio_t sw;              /**< GPIO_UNDEF: no push button */
    gpio_mode_t a_mode;     /**< GPIO_IN_PU, or GPIO_IN if A has no internal
                                 pull-up (then fit an external 10 kOhm) */
};

} // namespace mixeer::encoder_gpio
#endif
