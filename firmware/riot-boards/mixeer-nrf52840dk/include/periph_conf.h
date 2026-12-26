/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   nRF52840 DK peripheral configuration for Mixeer
 *
 * Same as RIOT's nrf52840dk, except:
 *  - PWM drives the DRV8833 IN1 inputs instead of the board LEDs
 *  - no SPI/UART on the Arduino header pins P1.01..P1.15, which are taken
 *    by the motor drivers (SPI_DEV(0) is the DK's second SPI, UART only
 *    the J-Link virtual COM port)
 */

#pragma once

#include "periph_cpu.h"
#include "cfg_clock_32_1.h"
#include "cfg_i2c_default.h"    /* I2C_DEV(0): P0.27 SCL, P0.26 SDA */
#include "cfg_rtt_default.h"
#include "cfg_timer_default.h"
#include "board.h"

#ifdef __cplusplus
extern "C" {
#endif

/* DRV8833 IN1 of faders 0..3 (PWM_DEV(0)) and 4..7 (PWM_DEV(1)) */
static const pwm_conf_t pwm_config[] = {
    { NRF_PWM0, { GPIO_PIN(1, 1), GPIO_PIN(1, 2), GPIO_PIN(1, 3), GPIO_PIN(1, 4) } },
    { NRF_PWM1, { GPIO_PIN(1, 5), GPIO_PIN(1, 6), GPIO_PIN(1, 7), GPIO_PIN(1, 8) } },
};
#define PWM_NUMOF           ARRAY_SIZE(pwm_config)

static const spi_conf_t spi_config[] = {
    {
        .dev  = NRF_SPIM2,
        .sclk = GPIO_PIN(0, 19),
        .mosi = GPIO_PIN(0, 20),
        .miso = GPIO_PIN(0, 21),
    }
};
#define SPI_NUMOF           ARRAY_SIZE(spi_config)

static const uart_conf_t uart_config[] = {
    { /* Mapped to USB virtual COM port */
        .dev        = NRF_UARTE0,
        .rx_pin     = GPIO_PIN(0, 8),
        .tx_pin     = GPIO_PIN(0, 6),
#ifdef MODULE_PERIPH_UART_HW_FC
        .rts_pin    = GPIO_UNDEF,
        .cts_pin    = GPIO_UNDEF,
#endif
        .irqn       = UARTE0_UART0_IRQn,
    },
};
#define UART_0_ISR          (isr_uart0)
#define UART_NUMOF          ARRAY_SIZE(uart_config)

#ifdef __cplusplus
}
#endif
