/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Mixeer pin map: nRF52840 DK (BOARD=mixeer-nrf52840dk), up to 8 faders
 *
 *   fader  wiper        IN1 (PWM)          IN2     DRV8833
 *     0    AIN0 P0.02   P1.01  PWM0 ch0    P1.10   #0 bridge A
 *     1    AIN1 P0.03   P1.02  PWM0 ch1    P1.11   #0 bridge B
 *     2    AIN2 P0.04   P1.03  PWM0 ch2    P1.12   #1 bridge A
 *     3    AIN3 P0.05   P1.04  PWM0 ch3    P1.13   #1 bridge B
 *     4    AIN4 P0.28   P1.05  PWM1 ch0    P1.14   #2 bridge A
 *     5    AIN5 P0.29   P1.06  PWM1 ch1    P1.15   #2 bridge B
 *     6    AIN6 P0.30   P1.07  PWM1 ch2    P1.09   #3 bridge A
 *     7    AIN7 P0.31   P1.08  PWM1 ch3    P1.00   #3 bridge B
 *
 *   nSLEEP / nFAULT       -    no pins left: tie nSLEEP high
 *   I2C0 (touch / LEDs)   P0.26 SDA, P0.27 SCL   (kept free)
 *   console               UART0 P0.06/P0.08 via the J-Link virtual COM port
 *
 * The PWM pins are set in boards/mixeer-nrf52840dk/include/periph_conf.h.
 *
 * Notes:
 *  - P0.05 (AIN3) is also the UART RTS line to the J-Link chip. RIOT
 *    doesn't use flow control and the J-Link side is an input, but check
 *    fader 3 for odd readings first.
 *  - P1.00 is the SWO trace pin; don't enable tracing.
 *  - Check P1.00 and P1.09 against your DK revision's header pinout.
 *  - The SAADC measures up to 3.6 V (VDD = 3.0 V on the DK), so the pot
 *    covers ~5/6 of the raw range. Calibration takes care of that.
 */

#pragma once

namespace mixeer::board {

inline constexpr std::array<FaderPins, 8> kFaders = {{
    { NRF52_AIN0, PWM_DEV(0), 0, GPIO_PIN(1, 10) },
    { NRF52_AIN1, PWM_DEV(0), 1, GPIO_PIN(1, 11) },
    { NRF52_AIN2, PWM_DEV(0), 2, GPIO_PIN(1, 12) },
    { NRF52_AIN3, PWM_DEV(0), 3, GPIO_PIN(1, 13) },
    { NRF52_AIN4, PWM_DEV(1), 0, GPIO_PIN(1, 14) },
    { NRF52_AIN5, PWM_DEV(1), 1, GPIO_PIN(1, 15) },
    { NRF52_AIN6, PWM_DEV(1), 2, GPIO_PIN(1, 9) },
    { NRF52_AIN7, PWM_DEV(1), 3, GPIO_PIN(1, 0) },
}};

inline constexpr gpio_t kDrvSleep = GPIO_UNDEF;
inline constexpr gpio_t kDrvFault = GPIO_UNDEF;

/* 16 MHz PWM clock / 1000 steps */
inline constexpr uint32_t kPwmFreq = 16000;

inline void adc_setup(adc_t) {}

} // namespace mixeer::board
