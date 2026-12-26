/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Types for the per-board pin maps (pinmaps/<BOARD>/mixeer_board.hpp)
 *
 * Each pin map provides, in namespace mixeer::board:
 *
 *   kFaders        std::array<FaderPins, N>, N = faders the board supports
 *   kDrvSleep      DRV8833 nSLEEP (all chips), GPIO_UNDEF if tied high
 *   kDrvFault      DRV8833 nFAULT (wired-OR, open drain), GPIO_UNDEF if unused
 *   kPwmFreq       motor PWM frequency in Hz
 *   adc_setup()    board specific ADC line setup after adc_init()
 *
 * The firmware uses the first MIXEER_FADERS entries of kFaders.
 */

#pragma once

#include <array>

#include "periph/adc.h"
#include "periph/gpio.h"
#include "periph/pwm.h"

#include "mixeer/config.hpp"

namespace mixeer::board {

/** Wiring of one fader: wiper to an ADC input, motor to a DRV8833 bridge */
struct FaderPins {
    adc_t   wiper;      /**< ADC line of the 10k pot wiper */
    pwm_t   pwm;        /**< PWM device driving the bridge's IN1 */
    uint8_t pwm_chan;   /**< channel of @ref pwm */
    gpio_t  in2;        /**< plain GPIO driving the bridge's IN2 */
};

} // namespace mixeer::board

#include "mixeer_board.hpp"

static_assert(mixeer::kNumFaders <= mixeer::board::kFaders.size(),
              "MIXEER_FADERS exceeds the faders this board's pin map supports");
