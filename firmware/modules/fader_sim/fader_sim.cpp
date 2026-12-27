/*
 * SPDX-License-Identifier: Apache-2.0
 */

#include <cstdlib>

#include "irq.h"
#include "ztimer.h"

#include "fader_sim.hpp"
#include "mixeer/config.hpp"

#if !__has_include("fader_sim_params.hpp")
#  error "This target has no fader_sim_params.hpp: the *_sim components are not supported here"
#endif
#include "fader_sim_params.hpp"

namespace mixeer::sim {

namespace {

struct SimFader {
    int32_t pos_milli = 0;      /**< raw ADC counts * 1000 */
    int32_t vel = 0;            /**< raw counts / s */
    int16_t duty = 0;
    uint32_t last_us = 0;
    bool touched = false;
};

SimFader faders[kNumChannels];
bool initialized = false;

/** Advance the physics of fader @p ch to now. Call with IRQs disabled. */
void integrate(unsigned ch)
{
    SimFader &f = faders[ch];
    uint32_t now = ztimer_now(ZTIMER_USEC);
    int64_t dt = now - f.last_us;
    f.last_us = now;

    int16_t duty = !kConnected[ch] ? 0 : (kInverted[ch] ? -f.duty : f.duty);
    int32_t mag = std::abs(duty);
    int32_t vel_target = 0;
    if (!f.touched && mag > kStictionDuty) {
        vel_target = int64_t(kSpeed) * (mag - kStictionDuty) / (kDutyMax - kStictionDuty);
        vel_target = duty < 0 ? -vel_target : vel_target;
    }
    /* first order lag towards the target speed */
    int64_t blend = dt >= kLagUs ? kLagUs : dt;
    f.vel += (vel_target - f.vel) * blend / kLagUs;

    f.pos_milli += int64_t(f.vel) * dt / 1000;
    if (f.pos_milli < kEndLow * 1000) {
        f.pos_milli = kEndLow * 1000;
        f.vel = 0;
    }
    if (f.pos_milli > kEndHigh * 1000) {
        f.pos_milli = kEndHigh * 1000;
        f.vel = 0;
    }
}

} // namespace

void init()
{
    unsigned state = irq_disable();
    if (!initialized) {
        uint32_t now = ztimer_now(ZTIMER_USEC);
        for (unsigned ch = 0; ch < kNumChannels; ch++) {
            faders[ch].last_us = now;
            /* start somewhere in the lower third, spread over the channels */
            faders[ch].pos_milli = (kEndLow + 300 + 100 * ch) * 1000;
        }
        initialized = true;
    }
    irq_restore(state);
}

uint16_t read_raw(unsigned ch)
{
    if (!kConnected[ch]) {
        /* empty slot: alternate between a pulled-down and a floating input */
        unsigned empty_before = 0;
        for (unsigned i = 0; i < ch; i++) {
            empty_before += !kConnected[i];
        }
        if (empty_before % 2 == 0) {
            return 0;
        }
        return kFloatLow + rand() % (kFloatHigh - kFloatLow + 1);
    }

    unsigned state = irq_disable();
    integrate(ch);
    int32_t raw = faders[ch].pos_milli / 1000;
    irq_restore(state);

    raw += (rand() % (2 * kNoise + 1)) - kNoise;
    return raw < 0 ? 0 : (raw > mixeer::kRawMax ? mixeer::kRawMax : raw);
}

void drive(unsigned ch, int16_t duty)
{
    unsigned state = irq_disable();
    integrate(ch);      /* up to now with the old duty */
    faders[ch].duty = duty;
    irq_restore(state);
}

void touch(unsigned ch, bool on)
{
    unsigned state = irq_disable();
    integrate(ch);
    faders[ch].touched = on;
    faders[ch].vel = 0;
    irq_restore(state);
}

void move(unsigned ch, uint16_t pos)
{
    int32_t span = kEndHigh - kEndLow;
    unsigned state = irq_disable();
    integrate(ch);
    faders[ch].pos_milli = (kEndLow + int32_t(pos) * span / kPosMax) * 1000;
    faders[ch].vel = 0;
    irq_restore(state);
}

bool touched(unsigned ch)
{
    return faders[ch].touched;
}

/* --- encoders --------------------------------------------------------------- */

namespace {
int detents[kNumChannels];
uint32_t press_until[kNumChannels];     /**< ms; button held until then */
constexpr uint32_t kPressMs = 80;
}

void turn(unsigned ch, int n)
{
    unsigned state = irq_disable();
    detents[ch] += n;
    irq_restore(state);
}

void press(unsigned ch)
{
    press_until[ch] = ztimer_now(ZTIMER_MSEC) + kPressMs;
}

int take_detents(unsigned ch)
{
    unsigned state = irq_disable();
    int n = detents[ch];
    detents[ch] = 0;
    irq_restore(state);
    return n;
}

bool pressed(unsigned ch)
{
    return int32_t(press_until[ch] - ztimer_now(ZTIMER_MSEC)) > 0;
}

} // namespace mixeer::sim

/* C entry points for the shell commands in sim_shell.c */
extern "C" {

unsigned mixeer_sim_channels(void)
{
    return mixeer::kNumChannels;
}

void mixeer_sim_touch(unsigned ch, int on)
{
    mixeer::sim::touch(ch, on);
}

void mixeer_sim_move(unsigned ch, unsigned pos)
{
    mixeer::sim::move(ch, pos);
}

int mixeer_sim_is_encoder(unsigned ch)
{
    return mixeer::is_encoder(ch);
}

void mixeer_sim_turn(unsigned ch, int detents)
{
    mixeer::sim::turn(ch, detents);
}

void mixeer_sim_press(unsigned ch)
{
    mixeer::sim::press(ch);
}

}
