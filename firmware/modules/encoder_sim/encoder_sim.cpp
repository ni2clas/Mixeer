/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Simulated encoders (fader_sim): `sim turn <ch> <detents>`,
 *          `sim press <ch>`
 */

#include "fader_sim.hpp"
#include "mixeer/config.hpp"
#include "mixeer/encoder.hpp"

namespace mixeer::encoder {

const char *name() { return "sim"; }

int init()
{
    sim::init();
    return 0;
}

int take_detents(unsigned ch) { return is_encoder(ch) ? sim::take_detents(ch) : 0; }
bool pressed(unsigned ch) { return is_encoder(ch) && sim::pressed(ch); }

} // namespace mixeer::encoder
