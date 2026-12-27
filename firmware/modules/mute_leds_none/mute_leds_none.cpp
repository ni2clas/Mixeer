/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   mute_leds_none: no LED driver (placeholder), stores the state only
 *
 * To add a driver, create modules/mute_leds_<chip>/ implementing
 * mixeer/mute_leds.hpp and select it with MIXEER_MUTE_LEDS=<chip>.
 */

#include <cstdint>

#include "mixeer/config.hpp"
#include "mixeer/mute_leds.hpp"

namespace mixeer::mute_leds {

namespace {
uint8_t state; /* bit n = LED of channel n */
static_assert(kMaxChannels <= 8, "state bitmap holds 8 channels");
}

const char *name() { return "none"; }

int init()
{
    state = 0;
    return 0;
}

void set(unsigned ch, bool on)
{
    if (ch < kNumChannels) {
        state = on ? (state | (1u << ch)) : (state & ~(1u << ch));
    }
}

bool get(unsigned ch)
{
    return ch < kNumChannels && (state & (1u << ch));
}

} // namespace mixeer::mute_leds
