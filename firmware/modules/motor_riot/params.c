/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   motor_riot: pull in the target's RIOT motor_driver parameters
 *
 * The target's motor_riot_params.h defines, in C:
 *
 *   static const motor_driver_params_t motor_riot_params[] = { ... };
 *
 * Motors are assigned to faders in order: all motors of entry 0, then of
 * entry 1, ... Set CONFIG_MOTOR_DRIVER_MAX in the target's target.mk if an
 * entry has more than 2 motors.
 */

#include "motor_driver.h"

#if !__has_include("motor_riot_params.h")
#  error "This target has no motor_riot_params.h: MIXEER_MOTOR=riot is not supported here"
#endif
#include "motor_riot_params.h"

const motor_driver_params_t *const mixeer_motor_riot_params = motor_riot_params;
const unsigned mixeer_motor_riot_numof = ARRAY_SIZE(motor_riot_params);
