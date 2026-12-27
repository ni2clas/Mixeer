/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Channel slot layout, usable from C (board configs) and C++
 *
 * Every channel slot holds a motorized fader or a rotary encoder. An
 * encoder uses the pins of its slot's fader: A on the wiper (ADC) pin,
 * B on the DRV8833 IN2 pin, its push button on the IN1 (PWM) pin.
 *
 * The Makefile defines MIXEER_CHANNELS, MIXEER_ENCODER_MASK and
 * MIXEER_ENCODER_0..7 (0 or 1) from MIXEER_CHANNELS / MIXEER_ENCODERS.
 */

#ifndef MIXEER_SLOTS_H
#define MIXEER_SLOTS_H

#ifndef MIXEER_CHANNELS
#  define MIXEER_CHANNELS 4
#endif
#ifndef MIXEER_ENCODER_MASK
#  define MIXEER_ENCODER_MASK 0
#endif

#ifndef MIXEER_ENCODER_0
#  define MIXEER_ENCODER_0 0
#endif
#ifndef MIXEER_ENCODER_1
#  define MIXEER_ENCODER_1 0
#endif
#ifndef MIXEER_ENCODER_2
#  define MIXEER_ENCODER_2 0
#endif
#ifndef MIXEER_ENCODER_3
#  define MIXEER_ENCODER_3 0
#endif
#ifndef MIXEER_ENCODER_4
#  define MIXEER_ENCODER_4 0
#endif
#ifndef MIXEER_ENCODER_5
#  define MIXEER_ENCODER_5 0
#endif
#ifndef MIXEER_ENCODER_6
#  define MIXEER_ENCODER_6 0
#endif
#ifndef MIXEER_ENCODER_7
#  define MIXEER_ENCODER_7 0
#endif

#define MIXEER_CAT_(a, b) a ## b
#define MIXEER_CAT(a, b)  MIXEER_CAT_(a, b)

#define MIXEER_FADER_PIN_0(pin) (pin)
#define MIXEER_FADER_PIN_1(pin) GPIO_UNDEF

/**
 * @brief   @p pin if slot @p slot (a literal 0..7) holds a fader, else
 *          GPIO_UNDEF
 *
 * For PWM configurations whose driver keeps driving its pins (nRF52): the
 * IN1 pin of an encoder slot carries the encoder's push button and must be
 * left out of the PWM peripheral.
 */
#define MIXEER_FADER_PIN(slot, pin) \
    MIXEER_CAT(MIXEER_FADER_PIN_, MIXEER_CAT(MIXEER_ENCODER_, slot))(pin)

#endif /* MIXEER_SLOTS_H */
