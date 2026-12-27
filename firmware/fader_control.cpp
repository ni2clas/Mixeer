/*
 * SPDX-License-Identifier: Apache-2.0
 */

#include <cstdlib>

#include "mbox.h"
#include "thread.h"
#include "ztimer.h"

#include "mixeer/fader_control.hpp"
#include "mixeer/lock.hpp"
#include "mixeer/motor.hpp"
#include "mixeer/position.hpp"
#include "mixeer/touch.hpp"

namespace mixeer {

const char *to_string(Mode mode)
{
    switch (mode) {
    case Mode::Idle:      return "idle";
    case Mode::Seek:      return "seek";
    case Mode::Manual:    return "manual";
    case Mode::Direct:    return "direct";
    case Mode::Calibrate: return "cal";
    }
    return "?";
}

namespace faders {

namespace {

/* --- timing and thresholds ------------------------------------------------- */
constexpr uint32_t kLoopUs        = 1000;   /**< 1 kHz control loop */
constexpr unsigned kVelTicks      = 4;      /**< speed = pos delta over 4 ms */
constexpr int      kDriftThresh   = 20;     /**< hand movement w/o touch sensor */
constexpr uint32_t kSeekTimeoutMs = 1500;
constexpr unsigned kSettleTicks   = 20;     /**< in deadband this long = done */
constexpr int      kStillBand     = 4;      /**< "not moving" in Manual */
constexpr uint32_t kReleaseMs     = 300;    /**< still this long = released */
constexpr uint32_t kReportMs      = 10;     /**< max Moved event rate */
constexpr int      kReportDelta   = 2;

/* Forward runs in fast decay, which has clearly less torque than slow decay:
 * Adafruit 5466 faders on 5 V don't start at 700 forward, 900 is reliable. */
constexpr int16_t  kCalDuty       = 900;
constexpr uint32_t kCalMinMs      = 150;    /**< ignore stall check at start */
constexpr uint32_t kCalWindowMs   = 60;     /**< stall: < kCalStallRaw per window */
constexpr int      kCalStallRaw   = 8;
constexpr uint32_t kCalTimeoutMs  = 2500;
constexpr int      kCalMinSpan    = 1000;   /**< raw counts for a valid sweep */

/** Requests from API callers, protected by `lock` */
struct Request {
    uint16_t target = 0;
    uint32_t target_gen = 0;
    int16_t  direct_duty = 0;
    uint32_t direct_until = 0;
    uint32_t direct_gen = 0;
    uint32_t cal_gen = 0;
};

/** Control thread private state of one fader */
struct Fader {
    Mode mode = Mode::Idle;
    Calibration cal;
    int32_t filt_q4 = 0;            /**< IIR filtered raw reading, Q4 */
    uint16_t pos_hist[kVelTicks] = {};
    unsigned hist_idx = 0;
    uint16_t target = 0;
    uint32_t seen_target_gen = 0;
    uint32_t seen_direct_gen = 0;
    uint32_t seen_cal_gen = 0;
    uint32_t since = 0;             /**< ms: mode entry or last activity */
    unsigned settle = 0;
    uint16_t reported = 0;
    uint32_t last_report = 0;
    uint16_t still_ref = 0;
    int16_t direct_duty = 0;
    uint32_t direct_until = 0;
    uint8_t cal_phase = 0;          /**< 1: driving +, 2: driving - */
    uint16_t cal_ref = 0;
    uint32_t cal_ref_t = 0;
    uint16_t cal_raw_a = 0;
};

mutex_t lock = MUTEX_INIT;
Request requests[kNumFaders];       /* lock */
FaderStatus published[kNumFaders];  /* lock */
Tuning tune;                        /* lock */

Fader state[kNumFaders];            /* control thread only */

msg_t event_queue[16];
mbox_t events;

char stack[THREAD_STACKSIZE_DEFAULT];

void post(EventType type, unsigned ch, uint16_t value)
{
    msg_t m;
    m.type = static_cast<uint16_t>(type);
    m.content.value = (uint32_t(ch) << 16) | value;
    mbox_try_put(&events, &m);      /* drop if nobody keeps up */
}

uint16_t normalize(uint16_t raw, const Calibration &cal)
{
    if (raw <= cal.raw_min) {
        return 0;
    }
    if (raw >= cal.raw_max) {
        return kPosMax;
    }
    return uint32_t(raw - cal.raw_min) * kPosMax / (cal.raw_max - cal.raw_min);
}

int16_t pd(int err, int vel, const Tuning &t)
{
    int32_t d = int32_t(t.kp_x16) * err / 16 - int32_t(t.kd) * vel;

    if (d > kDutyMax) {
        d = kDutyMax;
    }
    else if (d < -kDutyMax) {
        d = -kDutyMax;
    }
    if (d > 0 && d < t.duty_min) {
        d = t.duty_min;
    }
    else if (d < 0 && d > -t.duty_min) {
        d = -t.duty_min;
    }
    return d;
}

void enter(Fader &f, Mode mode, uint32_t now)
{
    f.mode = mode;
    f.since = now;
    f.settle = 0;
}

void enter_manual(Fader &f, uint16_t pos, uint32_t now)
{
    enter(f, Mode::Manual, now);
    f.still_ref = pos;
}

/** One state machine step; returns the motor duty and whether it is in
 *  raw bridge direction (calibration) instead of "positive = up". */
int16_t step(unsigned ch, Fader &f, const Request &r, const Tuning &t,
             uint16_t raw, uint16_t pos, int vel, bool touched, uint32_t now,
             bool &raw_dir)
{
    raw_dir = false;

    /* requests that preempt whatever the fader is doing */
    if (r.cal_gen != f.seen_cal_gen) {
        f.seen_cal_gen = r.cal_gen;
        enter(f, Mode::Calibrate, now);
        f.cal_phase = 1;
        f.cal_ref = raw;
        f.cal_ref_t = now;
    }
    else if (r.direct_gen != f.seen_direct_gen) {
        f.seen_direct_gen = r.direct_gen;
        enter(f, Mode::Direct, now);
        f.direct_duty = r.direct_duty;
        f.direct_until = r.direct_until;
    }

    switch (f.mode) {
    case Mode::Idle:
        if (r.target_gen != f.seen_target_gen) {
            f.seen_target_gen = r.target_gen;
            f.target = r.target;
            enter(f, Mode::Seek, now);
        }
        else if (touched || std::abs(int(pos) - int(f.target)) > kDriftThresh) {
            enter_manual(f, pos, now);
        }
        return 0;

    case Mode::Seek: {
        if (r.target_gen != f.seen_target_gen) {    /* retarget on the fly */
            f.seen_target_gen = r.target_gen;
            f.target = r.target;
            f.since = now;
        }
        if (touched) {
            enter_manual(f, pos, now);
            return 0;
        }
        int err = int(f.target) - int(pos);
        if (std::abs(err) <= t.deadband) {
            if (++f.settle >= kSettleTicks) {
                enter(f, Mode::Idle, now);
            }
            return 0;
        }
        f.settle = 0;
        if (now - f.since > kSeekTimeoutMs) {
            post(EventType::SeekTimeout, ch, pos);
            f.target = pos;
            enter(f, Mode::Idle, now);
            return 0;
        }
        return pd(err, vel, t);
    }

    case Mode::Manual:
        f.target = pos;
        if (std::abs(int(pos) - int(f.reported)) >= kReportDelta &&
            now - f.last_report >= kReportMs) {
            post(EventType::Moved, ch, pos);
            f.reported = pos;
            f.last_report = now;
        }
        if (touched || std::abs(int(pos) - int(f.still_ref)) > kStillBand) {
            f.still_ref = pos;
            f.since = now;
        }
        else if (now - f.since >= kReleaseMs) {
            if (pos != f.reported) {
                post(EventType::Moved, ch, pos);
                f.reported = pos;
            }
            /* the hand wins over targets sent while it held the fader */
            f.seen_target_gen = r.target_gen;
            enter(f, Mode::Idle, now);
        }
        return 0;

    case Mode::Direct:
        if (int32_t(f.direct_until - now) <= 0) {
            f.target = pos;
            f.seen_target_gen = r.target_gen;
            enter(f, Mode::Idle, now);
            return 0;
        }
        return f.direct_duty;

    case Mode::Calibrate: {
        raw_dir = true;
        bool stalled = false;
        if (now - f.since >= kCalMinMs && now - f.cal_ref_t >= kCalWindowMs) {
            stalled = std::abs(int(raw) - int(f.cal_ref)) < kCalStallRaw;
            f.cal_ref = raw;
            f.cal_ref_t = now;
        }
        stalled |= now - f.since > kCalTimeoutMs;

        if (!stalled) {
            return f.cal_phase == 1 ? kCalDuty : -kCalDuty;
        }
        if (f.cal_phase == 1) {
            f.cal_raw_a = raw;
            f.cal_phase = 2;
            f.since = now;
            f.cal_ref = raw;
            f.cal_ref_t = now;
            return -kCalDuty;
        }

        /* both end stops reached */
        int span = std::abs(int(f.cal_raw_a) - int(raw));
        if (span < kCalMinSpan) {
            post(EventType::CalFailed, ch, span);
        }
        else {
            int margin = span / 100;    /* make sure 0 and kPosMax are reachable */
            f.cal.raw_min = (f.cal_raw_a < raw ? f.cal_raw_a : raw) + margin;
            f.cal.raw_max = (f.cal_raw_a < raw ? raw : f.cal_raw_a) - margin;
            f.cal.motor_inverted = f.cal_raw_a < raw;
            f.cal.valid = true;
            post(EventType::CalDone, ch, span);
        }
        f.cal_phase = 0;
        f.target = normalize(raw, f.cal);
        f.seen_target_gen = r.target_gen;
        enter(f, Mode::Idle, now);
        return 0;
    }
    }
    return 0;
}

void *control_thread(void *)
{
    uint32_t now = ztimer_now(ZTIMER_MSEC);
    for (unsigned ch = 0; ch < kNumFaders; ch++) {
        Fader &f = state[ch];
        uint16_t raw = position::read_raw(ch);
        uint16_t pos = normalize(raw, f.cal);
        f.filt_q4 = int32_t(raw) << 4;
        for (auto &p : f.pos_hist) {
            p = pos;
        }
        f.target = pos;     /* start where the fader is, don't jump */
        f.reported = pos;
        f.since = now;
    }

    bool fault_before = false;
    uint32_t last = ztimer_now(ZTIMER_USEC);

    while (true) {
        ztimer_periodic_wakeup(ZTIMER_USEC, &last, kLoopUs);
        now = ztimer_now(ZTIMER_MSEC);

        Request req[kNumFaders];
        Tuning t;
        {
            Lock l(lock);
            for (unsigned ch = 0; ch < kNumFaders; ch++) {
                req[ch] = requests[ch];
            }
            t = tune;
        }

        bool fault = motor::fault();
        if (fault && !fault_before) {
            post(EventType::DriverFault, 0, 0);
        }
        fault_before = fault;

        FaderStatus st[kNumFaders];
        for (unsigned ch = 0; ch < kNumFaders; ch++) {
            Fader &f = state[ch];

            f.filt_q4 += ((int32_t(position::read_raw(ch)) << 4) - f.filt_q4) / 4;
            uint16_t raw = f.filt_q4 >> 4;
            uint16_t pos = normalize(raw, f.cal);
            int vel = int(pos) - int(f.pos_hist[f.hist_idx]);
            f.pos_hist[f.hist_idx] = pos;
            f.hist_idx = (f.hist_idx + 1) % kVelTicks;
            bool touched = touch::touched(ch);

            bool raw_dir;
            int16_t duty = step(ch, f, req[ch], t, raw, pos, vel, touched, now,
                                raw_dir);
            if (fault) {
                duty = 0;
            }
            motor::drive(ch, (f.cal.motor_inverted && !raw_dir) ? -duty : duty);

            st[ch] = FaderStatus{ f.mode, raw, pos, f.target, duty, touched, f.cal };
        }

        Lock l(lock);
        for (unsigned ch = 0; ch < kNumFaders; ch++) {
            published[ch] = st[ch];
        }
    }
    return nullptr;
}

} // namespace

int start()
{
    mbox_init(&events, event_queue, ARRAY_SIZE(event_queue));

    int res = position::init();
    if (res != 0) {
        return res;
    }
    res = motor::init();
    if (res != 0) {
        return res;
    }
    thread_create(stack, sizeof(stack), THREAD_PRIORITY_MAIN - 3,
                  0, control_thread, nullptr, "faders");
    return 0;
}

void set_target(unsigned ch, uint16_t pos)
{
    if (ch >= kNumFaders) {
        return;
    }
    Lock l(lock);
    requests[ch].target = pos > kPosMax ? kPosMax : pos;
    requests[ch].target_gen++;
}

void drive_direct(unsigned ch, int16_t duty, uint32_t ms)
{
    if (ch >= kNumFaders) {
        return;
    }
    if (duty > kDutyMax) {
        duty = kDutyMax;
    }
    else if (duty < -kDutyMax) {
        duty = -kDutyMax;
    }
    uint32_t until = ztimer_now(ZTIMER_MSEC) + ms;
    Lock l(lock);
    requests[ch].direct_duty = duty;
    requests[ch].direct_until = until;
    requests[ch].direct_gen++;
}

void calibrate(unsigned ch)
{
    if (ch >= kNumFaders) {
        return;
    }
    Lock l(lock);
    requests[ch].cal_gen++;
}

FaderStatus status(unsigned ch)
{
    Lock l(lock);
    return published[ch < kNumFaders ? ch : 0];
}

Tuning tuning()
{
    Lock l(lock);
    return tune;
}

void set_tuning(const Tuning &t)
{
    Lock l(lock);
    tune = t;
}

Event wait_event()
{
    msg_t m;
    mbox_get(&events, &m);
    return Event{ static_cast<EventType>(m.type),
                  static_cast<uint8_t>(m.content.value >> 16),
                  static_cast<uint16_t>(m.content.value & 0xffff) };
}

} // namespace faders

} // namespace mixeer
