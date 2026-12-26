/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Peripheral pins for Mixeer on the ESP32-S3-DevKitC-1
 *
 * Force-included before RIOT's periph_conf.h (see firmware/Makefile).
 * The order of the lists is the fader order: ADC_LINE(n) and channel n of
 * PWM_DEV(0) belong to fader n.
 */

#pragma once

/* Fader wipers: ADC1 channels only (ADC2 can't be used together with WiFi) */
#define ADC_GPIOS   { GPIO1, GPIO2, GPIO3, GPIO4, GPIO5, GPIO6, GPIO7, GPIO10 }

/* DRV8833 IN1 of faders 0..7. The ESP32-S3 LEDC has 8 channels in total,
 * all of them are used here. */
#define PWM0_GPIOS  { GPIO11, GPIO12, GPIO13, GPIO14, GPIO15, GPIO16, GPIO17, GPIO18 }

/* The board's PWM_DEV(1) would need channels that are all in use above */
#define PWM1_GPIOS  { }
