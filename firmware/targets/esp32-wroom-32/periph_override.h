/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Peripheral pins for Mixeer on the ESP32-DevKitC (WROOM-32)
 *
 * Force-included before RIOT's periph_conf.h (see firmware/Makefile).
 * The order of the lists is the fader order: ADC_LINE(n) and channel n of
 * PWM_DEV(0) belong to fader n.
 */

#pragma once

/* Fader wipers: all six ADC1 pins the module brings out (ADC2 can't be
 * used together with WiFi). GPIO34..39 are input only, ideal for this.
 * GPIO36/39 come last: many 30-pin DevKits print them only as VP/VN
 * (or SVP/SVN), so small builds get by with the numbered pins. */
#define ADC_GPIOS   { GPIO34, GPIO35, GPIO32, GPIO33, GPIO36, GPIO39 }

/* DRV8833 IN1 of faders 0..5 */
#define PWM0_GPIOS  { GPIO4, GPIO16, GPIO17, GPIO18, GPIO19, GPIO23 }

/* The board's PWM_DEV(1) pins are used as ADC/IN2 above */
#define PWM1_GPIOS  { }
