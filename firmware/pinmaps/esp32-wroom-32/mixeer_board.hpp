/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Mixeer pin map: ESP32-DevKitC (WROOM-32), up to 6 faders
 *
 *   fader  wiper (ADC1)  IN1 (PWM)  IN2     DRV8833
 *     0    GPIO36 (VP)   GPIO4      GPIO25  #0 bridge A
 *     1    GPIO39 (VN)   GPIO16     GPIO26  #0 bridge B
 *     2    GPIO34        GPIO17     GPIO27  #1 bridge A
 *     3    GPIO35        GPIO18     GPIO13  #1 bridge B
 *     4    GPIO32        GPIO19     GPIO14  #2 bridge A
 *     5    GPIO33        GPIO23     GPIO5   #2 bridge B
 *
 *   nSLEEP (all DRV8833)  GPIO2   strapping pin, low at boot: the drivers
 *                                 stay asleep while GPIO5/14 glitch at boot
 *   nFAULT                -       no pin left, leave unconnected
 *   I2C0 (touch / LEDs)   GPIO21 SDA, GPIO22 SCL   (board default, kept free)
 *   console               UART0 GPIO1/3 via the board's USB-UART port
 *
 * Why only 6 faders: the WROOM-32 brings out 6 ADC1 inputs, and each
 * fader also needs 2 outputs. 8 faders need ADC2 (no WiFi) plus an I/O
 * expander for the IN2 lines, or a different MCU.
 *
 * Notes:
 *  - The remaining strapping pins GPIO0/12/15 are left unused on purpose.
 *  - GPIO5/18/19/23 are also the default SPI_DEV(0) pins. Pick other pins
 *    if an SPI LED driver is added later.
 *  - Pot: ends to 3V3 / GND, wiper to the ADC pin. The ADC is nonlinear
 *    above ~2.5 V at 12 dB attenuation. The calibration margin hides the
 *    saturated top end; linearity correction can come later.
 */

#pragma once

#include "mixeer/esp32_adc.h"

namespace mixeer::board {

inline constexpr std::array<FaderPins, 6> kFaders = {{
    { ADC_LINE(0), PWM_DEV(0), 0, GPIO25 },
    { ADC_LINE(1), PWM_DEV(0), 1, GPIO26 },
    { ADC_LINE(2), PWM_DEV(0), 2, GPIO27 },
    { ADC_LINE(3), PWM_DEV(0), 3, GPIO13 },
    { ADC_LINE(4), PWM_DEV(0), 4, GPIO14 },
    { ADC_LINE(5), PWM_DEV(0), 5, GPIO5 },
}};

inline constexpr gpio_t kDrvSleep = GPIO2;
inline constexpr gpio_t kDrvFault = GPIO_UNDEF;

inline constexpr uint32_t kPwmFreq = 20000;     /* above the audible range */

inline void adc_setup(adc_t line)
{
    mixeer_esp32_adc_full_range(line);
}

} // namespace mixeer::board
