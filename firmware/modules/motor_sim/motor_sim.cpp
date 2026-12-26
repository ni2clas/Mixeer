/*
 * SPDX-License-Identifier: Apache-2.0
 */

#include "fader_sim.hpp"
#include "mixeer/motor.hpp"

namespace mixeer::motor {

const char *name() { return "sim"; }

int init()
{
    sim::init();
    return 0;
}

void drive(unsigned ch, int16_t duty) { sim::drive(ch, duty); }
void enable(bool) {}
bool fault() { return false; }

} // namespace mixeer::motor
