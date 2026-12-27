/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Mixeer: 1..8 motorized fader controller
 *
 * Threads (highest priority first):
 *   channels 1 kHz control loop of faders and encoders (channel_control.cpp)
 *   report   prints fader events
 *   main     bring-up shell
 */

#include <cstdio>

#include "mixeer/config.hpp"
#include "mixeer/encoder.hpp"
#include "mixeer/channel_control.hpp"
#include "mixeer/motor.hpp"
#include "mixeer/mute_leds.hpp"
#include "mixeer/position.hpp"
#include "mixeer/shell_cmds.hpp"
#include "mixeer/storage.hpp"
#include "mixeer/touch.hpp"

using namespace mixeer;

int main()
{
    printf("Mixeer on %s: %u channel slot(s), %u fader + %u encoder\n", RIOT_BOARD,
           kNumChannels, kNumFaderSlots, kNumEncoders);
    printf("components: motor=%s position=%s encoder=%s touch=%s mute_leds=%s "
           "storage=%s\n", motor::name(), position::name(), encoder::name(),
           touch::name(), mute_leds::name(), storage::name());

    if (touch::init() != 0) {
        puts("touch: init failed");
    }
    if (!touch::available()) {
        puts("touch: no sensor yet, detecting hand movement from position drift");
    }
    if (mute_leds::init() != 0) {
        puts("mute LEDs: init failed");
    }

    int res = channels::start();
    if (res != 0) {
        printf("channels: init failed (%d)\n", res);
    }
    else {
        puts("channels: running");
    }

    start_reporter();
    run_shell();
    return 0;
}
