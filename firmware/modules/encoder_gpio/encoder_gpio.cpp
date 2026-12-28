/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   EC11-style rotary encoders read with GPIO interrupts
 *
 * Both contacts interrupt on every edge. A state table decodes the
 * quadrature signal; contact bounce only produces invalid or back-and-forth
 * transitions, which cancel out, so no debouncing is needed. kQuarters
 * transitions make one detent (4 for the usual EC11 "20 detents, 20
 * pulses" parts).
 *
 * Pins: targets/<BOARD>/encoder_gpio_params.hpp, one entry per channel
 * slot (`kEncoders`). By convention they are the pins of the slot's fader:
 * A = wiper (ADC), B = DRV8833 IN2, switch = DRV8833 IN1 (PWM). init() must
 * run after motor::init(): on the ESP32 family the motor driver claims the
 * IN1 pins for its PWM and gpio_init() takes the pin back as an input.
 */

#include <array>
#include <type_traits>
#include <cerrno>
#include <cstdio>

#include "irq.h"
#include "periph/gpio.h"

#include "mixeer/config.hpp"
#include "mixeer/encoder.hpp"

#if __has_include("encoder_gpio_params.hpp")
#  include "encoder_gpio_params.hpp"
#else
#  error "This target has no encoder_gpio_params.hpp: it doesn't support MIXEER_ENCODER=gpio"
#endif

namespace mixeer::encoder {

namespace {

using encoder_gpio::kEncoders;
using encoder_gpio::kQuarters;

/* from the type: kEncoders may be const rather than constexpr (pin macros
 * that aren't constant expressions, e.g. on SAM0) */
static_assert(kEncoderMask == 0 ||
              std::tuple_size_v<std::remove_cv_t<decltype(kEncoders)>> >= kNumChannels,
              "encoder_gpio_params.hpp has fewer slots than MIXEER_CHANNELS");

struct State {
    uint8_t ab;             /**< last A/B levels, bit 1 = A */
    int16_t quarters;       /**< accumulated, taken by take_detents() */
};

State state[kNumChannels];

/** Quarter step for (previous AB << 2 | current AB): +1, -1 or 0 (none or
 *  invalid, i.e. a missed or bounced edge) */
constexpr int8_t kStep[16] = {
     0, -1, +1,  0,
    +1,  0,  0, -1,
    -1,  0,  0, +1,
     0, +1, -1,  0,
};

uint8_t read_ab(unsigned ch)
{
    const auto &p = kEncoders[ch];
    return (gpio_read(p.a) ? 2 : 0) | (gpio_read(p.b) ? 1 : 0);
}

void isr(void *arg)
{
    unsigned ch = reinterpret_cast<uintptr_t>(arg);
    State &s = state[ch];
    uint8_t ab = read_ab(ch);
    s.quarters += kStep[(s.ab << 2) | ab];
    s.ab = ab;
}

} // namespace

const char *name() { return "gpio"; }

int init()
{
    for (unsigned ch = 0; ch < kNumChannels; ch++) {
        if (!is_encoder(ch)) {
            continue;
        }
        const auto &p = kEncoders[ch];
        void *arg = reinterpret_cast<void *>(uintptr_t(ch));
        if (gpio_init_int(p.a, p.a_mode, GPIO_BOTH, isr, arg) != 0 ||
            gpio_init_int(p.b, GPIO_IN_PU, GPIO_BOTH, isr, arg) != 0) {
            printf("encoder %u: pin init failed\n", ch);
            return -EIO;
        }
        if (gpio_is_valid(p.sw) && gpio_init(p.sw, GPIO_IN_PU) != 0) {
            printf("encoder %u: switch pin init failed\n", ch);
            return -EIO;
        }
        state[ch].ab = read_ab(ch);
    }
    if (kNumEncoders) {
        printf("encoder: %u encoder(s), %u steps per detent\n", kNumEncoders,
               unsigned(kQuarters));
    }
    return 0;
}

int take_detents(unsigned ch)
{
    if (!is_encoder(ch)) {
        return 0;
    }
    unsigned irq = irq_disable();
    int detents = state[ch].quarters / kQuarters;
    state[ch].quarters -= detents * kQuarters;      /* keep the remainder */
    irq_restore(irq);
    return detents;
}

bool pressed(unsigned ch)
{
    return is_encoder(ch) && gpio_is_valid(kEncoders[ch].sw) &&
           !gpio_read(kEncoders[ch].sw);
}

} // namespace mixeer::encoder
