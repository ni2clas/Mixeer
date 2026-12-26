/*
 * SPDX-License-Identifier: Apache-2.0
 */

#include "mixeer/fader_io.hpp"
#include "mixeer/touch.hpp"

namespace mixeer::touch {

int init()
{
    /* TODO: initialize the touch controller once it's chosen */
    return 0;
}

bool touched(unsigned ch)
{
#if MIXEER_SIM
    return sim::touched(ch);
#else
    (void)ch;
    return false;
#endif
}

bool available()
{
#if MIXEER_SIM
    return true;
#else
    return false;
#endif
}

} // namespace mixeer::touch
