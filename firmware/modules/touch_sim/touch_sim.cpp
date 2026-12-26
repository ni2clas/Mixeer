/*
 * SPDX-License-Identifier: Apache-2.0
 */

#include "fader_sim.hpp"
#include "mixeer/touch.hpp"

namespace mixeer::touch {

const char *name() { return "sim"; }

int init()
{
    sim::init();
    return 0;
}

bool available() { return true; }
bool touched(unsigned ch) { return sim::touched(ch); }

} // namespace mixeer::touch
