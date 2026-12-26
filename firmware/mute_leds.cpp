/*
 * SPDX-License-Identifier: Apache-2.0
 */

#include <cstdint>

#include "mixeer/config.hpp"
#include "mixeer/mute_leds.hpp"

namespace mixeer::mute_leds {

namespace {
uint8_t state; /* bit n = LED of channel n */
static_assert(kMaxFaders <= 8, "state bitmap holds 8 channels");
}

int init()
{
    /* TODO: initialize the LED driver once it's chosen */
    state = 0;
    return 0;
}

void set(unsigned ch, bool on)
{
    if (ch >= kNumFaders) {
        return;
    }
    state = on ? (state | (1u << ch)) : (state & ~(1u << ch));
    /* TODO: push `state` to the LED driver */
}

bool get(unsigned ch)
{
    return ch < kNumFaders && (state & (1u << ch));
}

} // namespace mixeer::mute_leds
