/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Component interface: fader motor drive
 *
 * Exactly one implementation is linked, chosen with MIXEER_MOTOR
 * (module motor_<name> in firmware/modules/):
 *
 *   drv8833   TI DRV8833 dual H-bridge, PWM on IN1, GPIO on IN2
 *   riot      any H-bridge supported by RIOT's motor_driver module
 *   sim       simulated motors (BOARD=native64)
 *
 * Channel n is the motor of fader n, n < kNumChannels.
 */

#pragma once

#include <cstdint>

#include "mixeer/config.hpp"

namespace mixeer::motor {

/** Implementation name, for diagnostics */
const char *name();

/** Set up kNumChannels motors, coasting and powered; returns 0 or -errno */
int init();

/**
 * @brief   Drive motor @p ch
 *
 * @param duty  -kDutyMax..kDutyMax; the sign gives the direction, 0 must
 *              let the fader move freely by hand (coast) if the hardware
 *              can do that. Which way is "up" doesn't matter: calibration
 *              detects and compensates a reversed motor.
 */
void drive(unsigned ch, int16_t duty);

/** Power the motor stage up or down (sleep); no-op if not supported */
void enable(bool on);

/** True while the motor stage reports a fault; false if not supported */
bool fault();

} // namespace mixeer::motor
