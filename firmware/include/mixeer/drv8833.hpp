/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   One H-bridge of a TI DRV8833 dual motor driver
 *
 * The DRV8833 has no enable pin: speed is set by PWM on the inputs.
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
 */

#pragma once

#include "periph/gpio.h"
#include "periph/pwm.h"

#include "mixeer/config.hpp"

namespace mixeer {

class Drv8833Bridge {
public:
    /** Configure IN2. The PWM device must already be initialized with
     *  resolution kDutyMax. Leaves the bridge coasting. */
    void init(pwm_t pwm, uint8_t pwm_chan, gpio_t in2);

    /** -kDutyMax (reverse) .. +kDutyMax (forward), 0 = coast */
    void drive(int16_t duty);

    void coast() { drive(0); }
    void brake();

private:
    pwm_t   pwm_  = 0;
    uint8_t chan_ = 0;
    gpio_t  in2_  = GPIO_UNDEF;
};

} // namespace mixeer
