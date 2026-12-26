/*
 * SPDX-License-Identifier: Apache-2.0
 */

#if !MIXEER_SIM

#include <cerrno>
#include <cstdio>

#include "mixeer/drv8833.hpp"
#include "mixeer/fader_io.hpp"
#include "mixeer/pinmap.hpp"

namespace mixeer::io {

namespace {

Drv8833Bridge bridges[kNumFaders];

bool pwm_dev_used_before(unsigned ch)
{
    for (unsigned i = 0; i < ch; i++) {
        if (board::kFaders[i].pwm == board::kFaders[ch].pwm) {
            return true;
        }
    }
    return false;
}

} // namespace

int init()
{
    if (gpio_is_valid(board::kDrvSleep)) {
        gpio_init(board::kDrvSleep, GPIO_OUT);
        gpio_clear(board::kDrvSleep);           /* asleep until set up */
    }
    if (gpio_is_valid(board::kDrvFault)) {
        gpio_init(board::kDrvFault, GPIO_IN_PU);
    }

    for (unsigned ch = 0; ch < kNumFaders; ch++) {
        const auto &pins = board::kFaders[ch];

        if (!pwm_dev_used_before(ch)) {
            uint32_t freq = pwm_init(pins.pwm, PWM_LEFT, board::kPwmFreq, kDutyMax);
            if (freq == 0) {
                printf("io: PWM_DEV(%u) init failed\n", (unsigned)pins.pwm);
                return -EIO;
            }
            printf("io: PWM_DEV(%u) at %lu Hz\n", (unsigned)pins.pwm,
                   (unsigned long)freq);
        }
        if (adc_init(pins.wiper) != 0) {
            printf("io: ADC_LINE(%u) init failed\n", (unsigned)pins.wiper);
            return -EIO;
        }
        board::adc_setup(pins.wiper);
        bridges[ch].init(pins.pwm, pins.pwm_chan, pins.in2);
    }

    enable_drivers(true);
    return 0;
}

uint16_t read_raw(unsigned ch)
{
    int32_t v = adc_sample(board::kFaders[ch].wiper, ADC_RES_12BIT);
    if (v < 0) {
        return 0;
    }
    return v > kAdcMax ? kAdcMax : static_cast<uint16_t>(v);
}

void drive(unsigned ch, int16_t duty)
{
    bridges[ch].drive(duty);
}

void enable_drivers(bool on)
{
    if (gpio_is_valid(board::kDrvSleep)) {
        gpio_write(board::kDrvSleep, on);
    }
}

bool driver_fault()
{
    return gpio_is_valid(board::kDrvFault) && !gpio_read(board::kDrvFault);
}

} // namespace mixeer::io

#endif /* !MIXEER_SIM */
