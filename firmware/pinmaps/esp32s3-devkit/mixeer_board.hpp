/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Mixeer pin map: ESP32-S3-DevKitC-1, up to 8 faders
 *
 *   fader  wiper (ADC1)  IN1 (PWM)  IN2     DRV8833
 *     0    GPIO1         GPIO11     GPIO21  #0 bridge A
 *     1    GPIO2         GPIO12     GPIO38  #0 bridge B
 *     2    GPIO3         GPIO13     GPIO39  #1 bridge A
 *     3    GPIO4         GPIO14     GPIO40  #1 bridge B
 *     4    GPIO5         GPIO15     GPIO41  #2 bridge A
 *     5    GPIO6         GPIO16     GPIO42  #2 bridge B
 *     6    GPIO7         GPIO17     GPIO47  #3 bridge A
 *     7    GPIO10        GPIO18     GPIO48  #3 bridge B
 *
 *   nSLEEP (all DRV8833)  GPIO46  strapping pin with pull-down: the drivers
 *                                 stay asleep through reset and boot
 *   nFAULT                -       no pin left, leave unconnected
 *   I2C0 (touch / LEDs)   GPIO8 SDA, GPIO9 SCL   (board default, kept free)
 *   console               UART0 GPIO43/44 via the board's USB-UART port
 *
 * Notes:
 *  - GPIO38 (v1.1) or GPIO48 (v1.0) also drives the board's RGB LED. It
 *    flickers with the motor direction, which is harmless.
 *  - GPIO39..42 are the JTAG pins. Use the S3's built-in USB-JTAG instead.
 *  - Avoid GPIO35..37 on modules with octal PSRAM (N8R8 etc.).
 *  - Pot: ends to 3V3 / GND, wiper to the ADC pin. The ADC reads up to
 *    ~3.1 V at 12 dB attenuation, so the top millimetres saturate. The
 *    calibration margin hides that.
 */

#pragma once

#include "mixeer/esp32_adc.h"

namespace mixeer::board {

inline constexpr std::array<FaderPins, 8> kFaders = {{
    { ADC_LINE(0), PWM_DEV(0), 0, GPIO21 },
    { ADC_LINE(1), PWM_DEV(0), 1, GPIO38 },
    { ADC_LINE(2), PWM_DEV(0), 2, GPIO39 },
    { ADC_LINE(3), PWM_DEV(0), 3, GPIO40 },
    { ADC_LINE(4), PWM_DEV(0), 4, GPIO41 },
    { ADC_LINE(5), PWM_DEV(0), 5, GPIO42 },
    { ADC_LINE(6), PWM_DEV(0), 6, GPIO47 },
    { ADC_LINE(7), PWM_DEV(0), 7, GPIO48 },
}};

inline constexpr gpio_t kDrvSleep = GPIO46;
inline constexpr gpio_t kDrvFault = GPIO_UNDEF;

inline constexpr uint32_t kPwmFreq = 20000;     /* above the audible range */

inline void adc_setup(adc_t line)
{
    mixeer_esp32_adc_full_range(line);
}

} // namespace mixeer::board
