/*
 * SPDX-License-Identifier: Apache-2.0
 */

#include <cerrno>
#include <cstdio>

#include "mixeer/motor.hpp"
#include "motor_drv8833.hpp"

#if !__has_include("motor_drv8833_params.hpp")
#  error "This target has no motor_drv8833_params.hpp: MIXEER_MOTOR=drv8833 is not supported here"
#endif
#include "motor_drv8833_params.hpp"

namespace mixeer::motor {

namespace {

using drv8833::kBridges;

static_assert(kNumChannels <= kBridges.size(),
              "MIXEER_CHANNELS exceeds the DRV8833 bridges in motor_drv8833_params.hpp");

bool pwm_dev_used_before(unsigned ch)
{
    for (unsigned i = 0; i < ch; i++) {
        if (is_fader(i) && kBridges[i].pwm == kBridges[ch].pwm) {
            return true;
        }
    }
    return false;
}

} // namespace

const char *name()
{
    return "drv8833";
}

int init()
{
    if (gpio_is_valid(drv8833::kSleep)) {
        gpio_init(drv8833::kSleep, GPIO_OUT);
        gpio_clear(drv8833::kSleep);            /* asleep until set up */
    }
    if (gpio_is_valid(drv8833::kFault)) {
        gpio_init(drv8833::kFault, GPIO_IN_PU);
    }

    /* encoder slots use their bridge pins for the encoder: leave them alone,
     * and don't start a PWM device that only encoder slots would use */
    for (unsigned ch = 0; ch < kNumChannels; ch++) {
        if (!is_fader(ch)) {
            continue;
        }
        const auto &b = kBridges[ch];
        if (!pwm_dev_used_before(ch)) {
            uint32_t freq = pwm_init(b.pwm, PWM_LEFT, drv8833::kPwmFreq, kDutyMax);
            if (freq == 0) {
                printf("drv8833: PWM_DEV(%u) init failed\n", unsigned(b.pwm));
                return -EIO;
            }
            printf("drv8833: PWM_DEV(%u) at %lu Hz\n", unsigned(b.pwm),
                   static_cast<unsigned long>(freq));
        }
        gpio_init(b.in2, GPIO_OUT);
        drive(ch, 0);
    }
    printf("drv8833: %u fader slot(s)\n", kNumFaderSlots);

    enable(true);
    return 0;
}

void drive(unsigned ch, int16_t duty)
{
    if (!is_fader(ch)) {
        return;
    }
    const auto &b = kBridges[ch];

    if (duty > kDutyMax) {
        duty = kDutyMax;
    }
    else if (duty < -kDutyMax) {
        duty = -kDutyMax;
    }

    if (duty >= 0) {
        gpio_clear(b.in2);
        pwm_set(b.pwm, b.pwm_chan, duty);
    }
    else {
        gpio_set(b.in2);
        pwm_set(b.pwm, b.pwm_chan, kDutyMax + duty);  /* IN1 low = drive phase */
    }
}

void enable(bool on)
{
    if (gpio_is_valid(drv8833::kSleep)) {
        gpio_write(drv8833::kSleep, on);
    }
}

bool fault()
{
    return gpio_is_valid(drv8833::kFault) && !gpio_read(drv8833::kFault);
}

} // namespace mixeer::motor
