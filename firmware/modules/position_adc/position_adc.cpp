/*
 * SPDX-License-Identifier: Apache-2.0
 */

#include <cerrno>
#include <cstdio>

#include "mixeer/position.hpp"
#include "position_adc.hpp"

#if !__has_include("position_adc_params.hpp")
#  error "This target has no position_adc_params.hpp: MIXEER_POSITION=adc is not supported here"
#endif
#include "position_adc_params.hpp"

namespace mixeer::position {

static_assert(kNumChannels <= adc::kWipers.size(),
              "MIXEER_CHANNELS exceeds the ADC lines in position_adc_params.hpp");
static_assert(adc::kBits >= 1 && adc::kBits <= 16, "kBits out of range");

const char *name()
{
    return "adc";
}

int init()
{
    for (unsigned ch = 0; ch < kNumChannels; ch++) {
        if (!is_fader(ch)) {
            continue;       /* the encoder uses this pin as a digital input */
        }
        if (adc_init(adc::kWipers[ch]) != 0) {
            printf("position_adc: ADC_LINE(%u) init failed\n", unsigned(adc::kWipers[ch]));
            return -EIO;
        }
        adc::setup(adc::kWipers[ch]);
    }
    return 0;
}

uint16_t read_raw(unsigned ch)
{
    if (!is_fader(ch)) {
        return 0;
    }
    int32_t v = adc_sample(adc::kWipers[ch], adc::kResolution);
    if (v < 0) {
        return 0;
    }
    /* scale to 12 bit */
    if constexpr (adc::kBits > 12) {
        v >>= adc::kBits - 12;
    }
    else {
        v <<= 12 - adc::kBits;
    }
    return v > kRawMax ? kRawMax : static_cast<uint16_t>(v);
}

} // namespace mixeer::position
