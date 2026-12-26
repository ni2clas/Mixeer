/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   motor_drv8833: types for the target's motor_drv8833_params.hpp
 *
 * The DRV8833 has two H-bridges and no enable pin: speed is set by PWM on
 * the inputs.
 *
 *   IN1 IN2   bridge
 *    0   0    coast (outputs high-Z, fader moves freely by hand)
 *    1   0    forward
 *    0   1    reverse
 *    1   1    brake
 *
 * To need only one PWM channel per motor, IN1 gets PWM and IN2 a GPIO:
 *
 *   forward d:  IN2 = 0, IN1 = PWM d          (drive / coast: fast decay)
 *   reverse d:  IN2 = 1, IN1 = PWM (1 - d)    (drive / brake: slow decay)
 *
 * The two directions use different decay modes, so the same duty gives
 * somewhat different torque each way. The position loop absorbs this.
 *
 * The target's motor_drv8833_params.hpp provides, in mixeer::drv8833:
 *
 *   kBridges   std::array<BridgePins, N>, entry n drives fader n.
 *              Convention: fader 2k = chip k bridge A, 2k+1 = bridge B.
 *   kSleep     nSLEEP of all chips, GPIO_UNDEF if tied high
 *   kFault     nFAULT of all chips (wired-OR), GPIO_UNDEF if unused
 *   kPwmFreq   PWM frequency in Hz
 */

#pragma once

#include <array>

#include "periph/gpio.h"
#include "periph/pwm.h"

namespace mixeer::drv8833 {

/** Wiring of one H-bridge */
struct BridgePins {
    pwm_t   pwm;        /**< PWM device driving IN1 */
    uint8_t pwm_chan;   /**< channel of @ref pwm */
    gpio_t  in2;        /**< plain GPIO driving IN2 */
};

} // namespace mixeer::drv8833
