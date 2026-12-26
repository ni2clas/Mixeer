/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Simulated faders for BOARD=native64
 *
 * Models what matters for the control loop: stiction (no motion below a
 * minimum duty), a first order motor lag, end stops, ADC noise, and a
 * finger that holds the knob. Pin map parameters: pinmaps/native64.
 */

#if MIXEER_SIM

#include <cstdlib>

#include "irq.h"
#include "ztimer.h"

#include "mixeer/config.hpp"
#include "mixeer/fader_io.hpp"
#include "mixeer_board.hpp"

namespace mixeer {

namespace {

struct SimFader {
    int32_t pos_milli = 0;      /**< raw ADC counts * 1000 */
    int32_t vel = 0;            /**< raw counts / s */
    int16_t duty = 0;
    uint32_t last_us = 0;
    bool touched = false;
};

SimFader sim_faders[kNumFaders];

/** Advance the physics of @p f to now. Call with IRQs disabled. */
void integrate(unsigned ch, SimFader &f)
{
    uint32_t now = ztimer_now(ZTIMER_USEC);
    int64_t dt = now - f.last_us;
    f.last_us = now;

    int16_t duty = board::kSimInverted[ch] ? -f.duty : f.duty;
    int32_t mag = std::abs(duty);
    int32_t vel_target = 0;
    if (!f.touched && mag > board::kSimStictionDuty) {
        vel_target = int64_t(board::kSimSpeed) * (mag - board::kSimStictionDuty) /
                     (kDutyMax - board::kSimStictionDuty);
        vel_target = duty < 0 ? -vel_target : vel_target;
    }
    /* first order lag towards the target speed */
    int64_t blend = dt >= board::kSimLagUs ? board::kSimLagUs : dt;
    f.vel += (vel_target - f.vel) * blend / board::kSimLagUs;

    f.pos_milli += int64_t(f.vel) * dt / 1000;
    if (f.pos_milli < board::kSimRawMin * 1000) {
        f.pos_milli = board::kSimRawMin * 1000;
        f.vel = 0;
    }
    if (f.pos_milli > board::kSimRawMax * 1000) {
        f.pos_milli = board::kSimRawMax * 1000;
        f.vel = 0;
    }
}

} // namespace

namespace io {

int init()
{
    uint32_t now = ztimer_now(ZTIMER_USEC);
    for (unsigned ch = 0; ch < kNumFaders; ch++) {
        sim_faders[ch].last_us = now;
        /* start somewhere in the lower third, spread over the channels */
        sim_faders[ch].pos_milli = (board::kSimRawMin + 300 + 100 * ch) * 1000;
    }
    return 0;
}

uint16_t read_raw(unsigned ch)
{
    unsigned state = irq_disable();
    integrate(ch, sim_faders[ch]);
    int32_t raw = sim_faders[ch].pos_milli / 1000;
    irq_restore(state);

    raw += (rand() % (2 * board::kSimNoise + 1)) - board::kSimNoise;
    return raw < 0 ? 0 : (raw > kAdcMax ? kAdcMax : raw);
}

void drive(unsigned ch, int16_t duty)
{
    unsigned state = irq_disable();
    integrate(ch, sim_faders[ch]);
    sim_faders[ch].duty = duty;
    irq_restore(state);
}

void enable_drivers(bool) {}

bool driver_fault()
{
    return false;
}

} // namespace io

namespace sim {

void touch(unsigned ch, bool on)
{
    unsigned state = irq_disable();
    integrate(ch, sim_faders[ch]);
    sim_faders[ch].touched = on;
    sim_faders[ch].vel = 0;
    irq_restore(state);
}

void move(unsigned ch, uint16_t pos)
{
    int32_t span = board::kSimRawMax - board::kSimRawMin;
    unsigned state = irq_disable();
    integrate(ch, sim_faders[ch]);
    sim_faders[ch].pos_milli =
        (board::kSimRawMin + int32_t(pos) * span / kPosMax) * 1000;
    sim_faders[ch].vel = 0;
    irq_restore(state);
}

bool touched(unsigned ch)
{
    return sim_faders[ch].touched;
}

} // namespace sim

} // namespace mixeer

#endif /* MIXEER_SIM */
