/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   nRF52840 DK: up to 4 DRV8833 (8 faders), see README.md
 *
 * The PWM pins are set in riot-boards/mixeer-nrf52840dk/include/periph_conf.h.
 */

#pragma once

#include "motor_drv8833.hpp"

namespace mixeer::drv8833 {

inline constexpr std::array<BridgePins, 8> kBridges = {{
    { PWM_DEV(0), 0, GPIO_PIN(1, 10) },
    { PWM_DEV(0), 1, GPIO_PIN(1, 11) },
    { PWM_DEV(0), 2, GPIO_PIN(1, 12) },
    { PWM_DEV(0), 3, GPIO_PIN(1, 13) },
    { PWM_DEV(1), 0, GPIO_PIN(1, 14) },
    { PWM_DEV(1), 1, GPIO_PIN(1, 15) },
    { PWM_DEV(1), 2, GPIO_PIN(1, 9) },
    { PWM_DEV(1), 3, GPIO_PIN(1, 0) },
}};

/* No pins left: tie nSLEEP high */
inline constexpr gpio_t kSleep = GPIO_UNDEF;
inline constexpr gpio_t kFault = GPIO_UNDEF;

/* 16 MHz PWM clock / 1000 steps */
inline constexpr uint32_t kPwmFreq = 16000;

} // namespace mixeer::drv8833
