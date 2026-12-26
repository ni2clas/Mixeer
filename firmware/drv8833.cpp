/*
 * SPDX-License-Identifier: Apache-2.0
 */

#if !MIXEER_SIM

#include "mixeer/drv8833.hpp"

namespace mixeer {

void Drv8833Bridge::init(pwm_t pwm, uint8_t pwm_chan, gpio_t in2)
{
    pwm_  = pwm;
    chan_ = pwm_chan;
    in2_  = in2;
    gpio_init(in2_, GPIO_OUT);
    coast();
}

void Drv8833Bridge::drive(int16_t duty)
{
    if (duty > kDutyMax) {
        duty = kDutyMax;
    }
    else if (duty < -kDutyMax) {
        duty = -kDutyMax;
    }

    if (duty >= 0) {
        gpio_clear(in2_);
        pwm_set(pwm_, chan_, duty);
    }
    else {
        gpio_set(in2_);
        pwm_set(pwm_, chan_, kDutyMax + duty);  /* IN1 low = drive phase */
    }
}

void Drv8833Bridge::brake()
{
    gpio_set(in2_);
    pwm_set(pwm_, chan_, kDutyMax);
}

} // namespace mixeer

#endif /* !MIXEER_SIM */
