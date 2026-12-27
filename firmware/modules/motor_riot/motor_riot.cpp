/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   motor_riot: fader motors on RIOT's generic motor_driver
 *
 * Works with any H-bridge motor_driver supports (L298N, L293D, TB6612FNG,
 * DRV8871 style: PWM plus one or two direction pins, optional enable).
 *
 * Duty 0 must let the fader move freely by hand. motor_driver sets the PWM
 * to 0 for that: bridges whose PWM pin is an enable (L298N, L293D) then
 * coast. TB6612-style bridges brake at PWM 0 instead, so give each motor a
 * gpio_enable: this module disables the motor at duty 0.
 */

#include <cerrno>
#include <cstdio>

#include "motor_driver.h"

#include "mixeer/motor.hpp"

extern "C" {
extern const motor_driver_params_t *const mixeer_motor_riot_params;
extern const unsigned mixeer_motor_riot_numof;
}

namespace mixeer::motor {

namespace {

struct Slot {
    uint8_t driver;     /**< index into mixeer_motor_riot_params */
    uint8_t motor_id;   /**< motor on that driver */
};

motor_driver_t drivers[kNumChannels];     /* at most one driver per fader */
Slot slots[kNumChannels];

const motor_driver_params_t &params(unsigned ch)
{
    return mixeer_motor_riot_params[slots[ch].driver];
}

bool has_enable(unsigned ch)
{
    return gpio_is_valid(params(ch).motors[slots[ch].motor_id].gpio_enable);
}

} // namespace

const char *name()
{
    return "riot";
}

int init()
{
    /* the motors are assigned to the fader slots in order */
    unsigned ch = 0;
    auto next_fader = [](unsigned c) {
        while (c < kNumChannels && !is_fader(c)) {
            c++;
        }
        return c;
    };
    ch = next_fader(ch);
    unsigned assigned = 0;
    for (unsigned d = 0; d < mixeer_motor_riot_numof && ch < kNumChannels; d++) {
        int res = motor_driver_init(&drivers[d], &mixeer_motor_riot_params[d]);
        if (res != 0) {
            printf("motor_riot: driver %u init failed (%d)\n", d, res);
            return res;
        }
        for (uint8_t id = 0; id < mixeer_motor_riot_params[d].nb_motors &&
                             ch < kNumChannels; id++) {
            slots[ch] = Slot{ uint8_t(d), id };
            assigned++;
            ch = next_fader(ch + 1);
        }
    }
    if (assigned < kNumFaderSlots) {
        printf("motor_riot: motor_riot_params.h has %u motor(s), %u fader slot(s)\n",
               assigned, kNumFaderSlots);
        return -EINVAL;
    }
    for (unsigned c = 0; c < kNumChannels; c++) {
        drive(c, 0);
    }
    printf("motor_riot: %u fader slot(s) on RIOT motor_driver\n", kNumFaderSlots);
    return 0;
}

void drive(unsigned ch, int16_t duty)
{
    if (!is_fader(ch)) {
        return;
    }
    const Slot &s = slots[ch];
    const motor_driver_t *drv = &drivers[s.driver];

    if (duty == 0) {
        motor_set(drv, s.motor_id, 0);
        if (has_enable(ch)) {
            motor_disable(drv, s.motor_id);     /* coast */
        }
        return;
    }
    if (has_enable(ch)) {
        motor_enable(drv, s.motor_id);
    }
    int32_t pwm = int32_t(duty) * int32_t(params(ch).pwm_resolution) / kDutyMax;
    motor_set(drv, s.motor_id, pwm);
}

void enable(bool on)
{
    for (unsigned ch = 0; ch < kNumChannels; ch++) {
        if (!on) {
            drive(ch, 0);
        }
    }
}

bool fault()
{
    return false;   /* motor_driver has no fault reporting */
}

} // namespace mixeer::motor
