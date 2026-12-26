/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   ESP32-S3-DevKitC-1: example for MIXEER_MOTOR=riot, up to 4 faders
 *
 * Two L298N (or L293D) dual H-bridges: ENx = PWM (coasts at PWM 0, so the
 * faders can be moved by hand), INx1/INx2 = direction. Reuses the PWM pins
 * of periph_override.h and the DRV8833 IN2 pins as direction pins.
 *
 *   fader  ENx (PWM)  INx1    INx2
 *     0    GPIO11     GPIO21  GPIO38
 *     1    GPIO12     GPIO39  GPIO40
 *     2    GPIO13     GPIO41  GPIO42
 *     3    GPIO14     GPIO47  GPIO48
 *
 * Note: an L298N drops ~2 V, too much for the 5 V fader motors; run VM at
 * 7..9 V (the Adafruit 5466 motor is rated 6..10 V).
 */

#pragma once

#include "motor_driver.h"

#define MIXEER_RIOT_MOTOR(chan, dir0, dir1) \
    { (chan), GPIO_UNDEF, (dir0), { (dir1) }, false }

static const motor_driver_params_t motor_riot_params[] = {
    {
        .mode = MOTOR_DRIVER_2_DIRS,
        .pwm_dev = PWM_DEV(0),
        .pwm_mode = PWM_LEFT,
        .pwm_frequency = 20000,
        .pwm_resolution = 1000,
        .brake_inverted = false,
        .enable_inverted = false,
        .nb_motors = 4,
        .motors = {
            MIXEER_RIOT_MOTOR(0, GPIO21, GPIO38),
            MIXEER_RIOT_MOTOR(1, GPIO39, GPIO40),
            MIXEER_RIOT_MOTOR(2, GPIO41, GPIO42),
            MIXEER_RIOT_MOTOR(3, GPIO47, GPIO48),
        },
        .motor_set_post_cb = NULL,
    },
};
