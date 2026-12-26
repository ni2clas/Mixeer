/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   ESP32-S3-DevKitC-1: up to 4 DRV8833 (8 faders), see README.md
 */

#pragma once

#include "motor_drv8833.hpp"

namespace mixeer::drv8833 {

/* IN1 = channel n of PWM_DEV(0) = n-th entry of PWM0_GPIOS (GPIO11..18) */
inline constexpr std::array<BridgePins, 8> kBridges = {{
    { PWM_DEV(0), 0, GPIO21 },
    { PWM_DEV(0), 1, GPIO38 },
    { PWM_DEV(0), 2, GPIO39 },
    { PWM_DEV(0), 3, GPIO40 },
    { PWM_DEV(0), 4, GPIO41 },
    { PWM_DEV(0), 5, GPIO42 },
    { PWM_DEV(0), 6, GPIO47 },
    { PWM_DEV(0), 7, GPIO48 },
}};

/* Strapping pin with pull-down: the chips stay asleep through boot */
inline constexpr gpio_t kSleep = GPIO46;
inline constexpr gpio_t kFault = GPIO_UNDEF;

inline constexpr uint32_t kPwmFreq = 20000;     /* above the audible range */

} // namespace mixeer::drv8833
