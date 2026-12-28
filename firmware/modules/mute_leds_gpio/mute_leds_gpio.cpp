/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   One mute LED per channel, each on its own GPIO
 *
 * For a few channels: each LED with a series resistor from the pin to GND,
 * or to 3V3 with active_low. Size it for the pin's drive current, e.g.
 * 1 kOhm (about 1.5 mA) for a red LED at 3.3 V on a SAMD21.
 */

#include <array>
#include <cstdint>
#include <type_traits>

#include "periph/gpio.h"

#include "mixeer/config.hpp"
#include "mixeer/mute_leds.hpp"
#include "mute_leds_gpio.hpp"
#include "mute_leds_gpio_params.hpp"

namespace mixeer::mute_leds {

namespace {

using mute_leds_gpio::kLeds;

/* from the type: kLeds may be const rather than constexpr (SAM0 pin macros) */
static_assert(std::tuple_size_v<std::remove_cv_t<decltype(kLeds)>> >= kNumChannels,
              "mute_leds_gpio_params.hpp needs one LED per channel slot");

uint8_t state;  /* bit n = LED of channel n */

void write(unsigned ch, bool on)
{
    gpio_write(kLeds[ch].pin, on != kLeds[ch].active_low);
}

} // namespace

const char *name() { return "gpio"; }

int init()
{
    state = 0;
    for (unsigned ch = 0; ch < kNumChannels; ch++) {
        if (gpio_init(kLeds[ch].pin, GPIO_OUT) != 0) {
            return -1;
        }
        write(ch, false);
    }
    return 0;
}

void set(unsigned ch, bool on)
{
    if (ch < kNumChannels) {
        state = on ? (state | (1u << ch)) : (state & ~(1u << ch));
        write(ch, on);
    }
}

bool get(unsigned ch)
{
    return ch < kNumChannels && (state & (1u << ch));
}

} // namespace mixeer::mute_leds
