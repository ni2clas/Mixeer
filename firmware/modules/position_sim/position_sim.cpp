/*
 * SPDX-License-Identifier: Apache-2.0
 */

#include "fader_sim.hpp"
#include "mixeer/position.hpp"

namespace mixeer::position {

const char *name() { return "sim"; }

int init()
{
    sim::init();
    return 0;
}

uint16_t read_raw(unsigned ch) { return sim::read_raw(ch); }

} // namespace mixeer::position
