/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   ESP32-DevKitC (WROOM-32): up to 3 DRV8833 (6 faders), see README.md
 */

#pragma once

#include "motor_drv8833.hpp"

namespace mixeer::drv8833 {

/* IN1 = channel n of PWM_DEV(0) = n-th entry of PWM0_GPIOS */
inline constexpr std::array<BridgePins, 6> kBridges = {{
    { PWM_DEV(0), 0, GPIO25 },
    { PWM_DEV(0), 1, GPIO26 },
    { PWM_DEV(0), 2, GPIO27 },
    { PWM_DEV(0), 3, GPIO13 },
    { PWM_DEV(0), 4, GPIO14 },
    { PWM_DEV(0), 5, GPIO5 },
}};

/* Strapping pin, low at boot: the chips stay asleep while GPIO5/14 glitch */
inline constexpr gpio_t kSleep = GPIO2;
inline constexpr gpio_t kFault = GPIO_UNDEF;

inline constexpr uint32_t kPwmFreq = 20000;     /* above the audible range */

} // namespace mixeer::drv8833
