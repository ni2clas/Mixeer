/*
 * SPDX-License-Identifier: Apache-2.0
 */

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "checksum/crc32.h"
#include "mbox.h"
#include "thread.h"
#include "ztimer.h"

#include "mixeer/channel_control.hpp"
#include "mixeer/encoder.hpp"
#include "mixeer/lock.hpp"
#include "mixeer/motor.hpp"
#include "mixeer/mute_leds.hpp"
#include "mixeer/position.hpp"
#include "mixeer/storage.hpp"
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

const char *to_string(CalState state)
{
    switch (state) {
    case CalState::None:   return "not calibrated";
    case CalState::Ok:     return "ok";
    case CalState::Absent: return "not connected";
    case CalState::Failed: return "FAILED";
    }
    return "?";
}

namespace channels {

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
constexpr uint32_t kCalProbeMs    = 50;     /**< motor off: is the input floating? */
constexpr int      kCalNoiseRaw   = 120;    /**< more peak-peak = floating input */
constexpr int      kCalAbsentRaw  = 60;     /**< moved less = nothing connected */

constexpr uint32_t kAutoCalDelayMs = 1500;  /**< boot: time to read the warning */

/* encoders: 64 slow detents for the full range, 4x faster when spun */
constexpr int      kEncCounts     = 16;     /**< value change per detent */
constexpr uint32_t kEncFastMs     = 40;     /**< detents closer = spinning */
constexpr int      kEncFastMult   = 4;
constexpr uint32_t kButtonDebounceMs = 15;
constexpr uint32_t kBootCheckMs    = 64;    /**< boot: sample stored faders */
constexpr int      kBootTolPct     = 5;     /**< boot: allowed beyond the span */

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
    uint8_t cal_phase = 0;          /**< 1: probe, 2: driving +, 3: driving - */
    uint16_t cal_ref = 0;
    uint32_t cal_ref_t = 0;
    uint16_t cal_raw_a = 0;
    uint16_t cal_lo = 0;            /**< probe: lowest / highest reading */
    uint16_t cal_hi = 0;
    uint16_t cal_start = 0;         /**< reading at the start of the sweep */
    bool cal_timed_out = false;     /**< a phase ended without an end stop */

    /* encoder slots */
    uint32_t last_detent = 0;
    uint32_t btn_since = 0;         /**< raw button state unchanged since */
    bool btn_raw = false;
    bool btn_stable = false;        /**< debounced */
};

/** Stored calibration record (storage component), version in fingerprint() */
struct Record {
    uint32_t fingerprint;
    uint8_t slots;
    uint8_t reserved[3];
    struct {
        uint16_t raw_min;
        uint16_t raw_max;
        uint8_t state;
        uint8_t motor_inverted;
        uint8_t reserved[2];
    } fader[kMaxChannels];
};

mutex_t lock = MUTEX_INIT;
Request requests[kNumChannels];       /* lock */
ChannelStatus published[kNumChannels];  /* lock */
Tuning tune;                        /* lock */
uint32_t forget_gen = 0;            /* lock */
bool muted[kNumChannels];           /* lock */

volatile bool auto_cal_warning = false;
uint8_t cal_session = 0;            /**< slots calibrating, control thread only */
bool cal_save = false;              /**< session over: store the result */

Fader state[kNumChannels];            /* control thread only */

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

void apply_mute(unsigned ch, bool on)
{
    {
        Lock l(lock);
        if (muted[ch] == on) {
            return;
        }
        muted[ch] = on;
    }
    mute_leds::set(ch, on);
    post(EventType::MuteChanged, ch, on);
}

/** One step of encoder channel @p ch: value from turns, mute from presses */
void encoder_step(unsigned ch, Fader &f, const Request &r, bool mute, uint32_t now)
{
    if (r.target_gen != f.seen_target_gen) {       /* host sets the value */
        f.seen_target_gen = r.target_gen;
        f.target = r.target;
        f.reported = r.target;
    }

    int detents = encoder::take_detents(ch);
    if (detents != 0) {
        int per = now - f.last_detent < kEncFastMs ? kEncCounts * kEncFastMult
                                                   : kEncCounts;
        f.last_detent = now;
        int v = int(f.target) + detents * per;
        v = v < 0 ? 0 : (v > kPosMax ? kPosMax : v);
        if (v != f.target) {
            f.target = v;
            f.reported = v;
            post(EventType::Moved, ch, v);
        }
    }

    bool raw = encoder::pressed(ch);
    if (raw != f.btn_raw) {
        f.btn_raw = raw;
        f.btn_since = now;
    }
    else if (raw != f.btn_stable && now - f.btn_since >= kButtonDebounceMs) {
        f.btn_stable = raw;
        if (raw) {
            apply_mute(ch, !mute);
        }
    }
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

void begin_cal(unsigned ch, Fader &f, uint16_t raw, uint32_t now)
{
    enter(f, Mode::Calibrate, now);
    f.cal_phase = 1;
    f.cal_lo = raw;
    f.cal_hi = raw;
    cal_session |= 1u << ch;
}

/** Calibration of @p ch is over: apply @p state, report, back to Idle */
void end_cal(unsigned ch, Fader &f, const Request &r, CalState state,
             uint16_t raw, int span, uint32_t now)
{
    if (state == CalState::Ok) {
        int margin = span / 100;    /* make sure 0 and kPosMax are reachable */
        uint16_t lo = f.cal_raw_a < raw ? f.cal_raw_a : raw;
        uint16_t hi = f.cal_raw_a < raw ? raw : f.cal_raw_a;
        f.cal = Calibration{ uint16_t(lo + margin), uint16_t(hi - margin),
                             f.cal_raw_a < raw, CalState::Ok };
        post(EventType::CalDone, ch, span);
    }
    else {
        f.cal = Calibration{};
        f.cal.state = state;
        post(state == CalState::Absent ? EventType::CalAbsent : EventType::CalFailed,
             ch, state == CalState::Absent ? raw : span);
    }
    f.cal_phase = 0;
    f.target = normalize(raw, f.cal);
    f.seen_target_gen = r.target_gen;
    enter(f, Mode::Idle, now);

    cal_session &= ~(1u << ch);
    if (cal_session == 0) {
        cal_save = true;
    }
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
        begin_cal(ch, f, raw, now);
    }
    else if (r.direct_gen != f.seen_direct_gen) {
        f.seen_direct_gen = r.direct_gen;
        enter(f, Mode::Direct, now);
        f.direct_duty = r.direct_duty;
        f.direct_until = r.direct_until;
    }

    switch (f.mode) {
    case Mode::Idle:
        if (!f.cal.usable()) {
            return 0;       /* nothing (known) connected: ignore the input */
        }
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
        uint32_t in_phase = now - f.since;

        if (f.cal_phase == 1) {
            /* motor off: a floating (unconnected) ADC input is noisy */
            f.cal_lo = raw < f.cal_lo ? raw : f.cal_lo;
            f.cal_hi = raw > f.cal_hi ? raw : f.cal_hi;
            if (in_phase < kCalProbeMs) {
                return 0;
            }
            if (f.cal_hi - f.cal_lo > kCalNoiseRaw) {
                end_cal(ch, f, r, CalState::Absent, raw, 0, now);
                return 0;
            }
            f.cal_phase = 2;
            f.since = now;
            f.cal_ref = raw;
            f.cal_ref_t = now;
            f.cal_start = raw;
            f.cal_timed_out = false;
            return kCalDuty;
        }

        bool stalled = false;
        if (in_phase >= kCalMinMs && now - f.cal_ref_t >= kCalWindowMs) {
            stalled = std::abs(int(raw) - int(f.cal_ref)) < kCalStallRaw;
            f.cal_ref = raw;
            f.cal_ref_t = now;
        }
        if (in_phase > kCalTimeoutMs) {
            stalled = true;
            f.cal_timed_out = true;     /* never came to rest at an end stop */
        }
        if (!stalled) {
            return f.cal_phase == 2 ? kCalDuty : -kCalDuty;
        }
        if (f.cal_phase == 2) {
            f.cal_raw_a = raw;
            f.cal_phase = 3;
            f.since = now;
            f.cal_ref = raw;
            f.cal_ref_t = now;
            return -kCalDuty;
        }

        /* both end stops reached */
        int span = std::abs(int(f.cal_raw_a) - int(raw));
        int moved = std::abs(int(f.cal_raw_a) - int(f.cal_start));
        moved = span > moved ? span : moved;
        CalState result = CalState::Ok;
        if (f.cal_timed_out || span < kCalMinSpan) {
            result = moved < kCalAbsentRaw ? CalState::Absent : CalState::Failed;
        }
        end_cal(ch, f, r, result, raw, span, now);
        return 0;
    }
    }
    return 0;
}

/** Identifies what a stored record is valid for; "v1" is the record layout */
uint32_t fingerprint()
{
    char id[96];
    int n = snprintf(id, sizeof(id), "mixeer-cal-v1 %s %s %s %u %lx", RIOT_BOARD,
                     motor::name(), position::name(), kNumChannels,
                     static_cast<unsigned long>(kEncoderMask));
    return crc32(id, n > 0 ? size_t(n) : 0);
}

int storage_state = -ENODEV;        /**< storage::init() result */

/** Store the calibration of all slots */
void store()
{
    /* a flash erase can stall the CPU for ~100 ms: don't leave motors running */
    for (unsigned ch = 0; ch < kNumChannels; ch++) {
        motor::drive(ch, 0);
    }

    Record rec;
    memset(&rec, 0, sizeof(rec));
    rec.fingerprint = fingerprint();
    rec.slots = kNumChannels;
    unsigned connected = 0;
    for (unsigned ch = 0; ch < kNumChannels; ch++) {
        if (!is_fader(ch)) {
            continue;
        }
        const Calibration &c = state[ch].cal;
        rec.fader[ch].raw_min = c.raw_min;
        rec.fader[ch].raw_max = c.raw_max;
        rec.fader[ch].state = uint8_t(c.state);
        rec.fader[ch].motor_inverted = c.motor_inverted;
        connected += c.usable();
    }

    int res = storage_state;
    if (res == 0) {
        /* nothing found (all unplugged?): keep what is stored, retry next boot */
        res = connected ? storage::save(&rec, sizeof(rec)) : -ENODEV;
    }
    post(EventType::CalSaved, connected, uint16_t(-res));
}

/** Load the stored calibration and check it against the faders.
 *  Returns true if every slot needs a fresh calibration. */
bool boot()
{
    storage_state = storage::init();
    if (kNumFaderSlots == 0) {
        return false;           /* encoders only: nothing to calibrate */
    }

    Record rec;
    int res = storage_state;
    if (res == 0) {
        res = storage::load(&rec, sizeof(rec));
    }

    AutoCalReason reason = AutoCalReason::NothingStored;
    unsigned bad_ch = 0;
    if (res == 0 && rec.fingerprint == fingerprint() && rec.slots == kNumChannels) {
        for (unsigned ch = 0; ch < kNumChannels; ch++) {
            const auto &r = rec.fader[ch];
            CalState st = r.state <= uint8_t(CalState::Failed) ? CalState(r.state)
                                                               : CalState::None;
            state[ch].cal = Calibration{ r.raw_min, r.raw_max,
                                         r.motor_inverted != 0, st };
        }

        /* the stored faders must still read like faders within their span */
        uint16_t lo[kNumChannels], hi[kNumChannels];
        for (unsigned ch = 0; ch < kNumChannels; ch++) {
            lo[ch] = hi[ch] = position::read_raw(ch);
        }
        uint32_t t0 = ztimer_now(ZTIMER_MSEC);
        while (ztimer_now(ZTIMER_MSEC) - t0 < kBootCheckMs) {
            ztimer_sleep(ZTIMER_MSEC, 1);
            for (unsigned ch = 0; ch < kNumChannels; ch++) {
                uint16_t v = position::read_raw(ch);
                lo[ch] = v < lo[ch] ? v : lo[ch];
                hi[ch] = v > hi[ch] ? v : hi[ch];
            }
        }
        bool fits = true;
        for (unsigned ch = 0; ch < kNumChannels && fits; ch++) {
            const Calibration &c = state[ch].cal;
            if (!is_fader(ch) || !c.usable()) {
                continue;
            }
            int tol = (c.raw_max - c.raw_min) * (kBootTolPct + 1) / 100;
            fits = hi[ch] - lo[ch] <= kCalNoiseRaw &&
                   lo[ch] + tol >= c.raw_min && hi[ch] <= c.raw_max + tol;
            bad_ch = ch;
        }
        if (fits) {
            unsigned n = 0;
            for (unsigned ch = 0; ch < kNumChannels; ch++) {
                n += is_fader(ch) && state[ch].cal.usable();
            }
            post(EventType::CalLoaded, n, 0);
            return false;
        }
        reason = AutoCalReason::Mismatch;
    }
    else if (res == 0 || res == -EINVAL) {
        reason = AutoCalReason::OtherConfig;
    }

    for (unsigned ch = 0; ch < kNumChannels; ch++) {
        state[ch].cal = Calibration{};
    }
    post(EventType::AutoCal, bad_ch, uint16_t(reason));
    auto_cal_warning = true;
    ztimer_sleep(ZTIMER_MSEC, kAutoCalDelayMs);
    auto_cal_warning = false;   /* from here the faders are in Calibrate */
    return true;
}

void *control_thread(void *)
{
    bool auto_cal = boot();
    for (unsigned ch = 0; ch < kNumChannels; ch++) {
        if (is_encoder(ch)) {   /* always in use, nothing to calibrate */
            state[ch].cal = Calibration{ 0, kRawMax, false, CalState::Ok };
        }
    }

    uint32_t now = ztimer_now(ZTIMER_MSEC);
    for (unsigned ch = 0; ch < kNumChannels; ch++) {
        Fader &f = state[ch];
        f.since = now;
        if (is_encoder(ch)) {
            continue;       /* value 0 until turned or set by the host */
        }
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
    uint32_t seen_forget_gen = 0;
    uint32_t last = ztimer_now(ZTIMER_USEC);

    while (true) {
        ztimer_periodic_wakeup(ZTIMER_USEC, &last, kLoopUs);
        now = ztimer_now(ZTIMER_MSEC);

        Request req[kNumChannels];
        Tuning t;
        uint32_t fgen;
        bool mute[kNumChannels];
        {
            Lock l(lock);
            for (unsigned ch = 0; ch < kNumChannels; ch++) {
                req[ch] = requests[ch];
                mute[ch] = muted[ch];
            }
            t = tune;
            fgen = forget_gen;
        }

        bool fault = motor::fault();
        if (fault && !fault_before) {
            post(EventType::DriverFault, 0, 0);
        }
        fault_before = fault;

        ChannelStatus st[kNumChannels];
        for (unsigned ch = 0; ch < kNumChannels; ch++) {
            Fader &f = state[ch];

            if (is_encoder(ch)) {
                encoder_step(ch, f, req[ch], mute[ch], now);
                st[ch] = ChannelStatus{ true, mute[ch], Mode::Idle, 0, f.target,
                                        f.target, 0, false, f.cal };
                continue;
            }

            f.filt_q4 += ((int32_t(position::read_raw(ch)) << 4) - f.filt_q4) / 4;
            uint16_t raw = f.filt_q4 >> 4;
            uint16_t pos = normalize(raw, f.cal);
            int vel = int(pos) - int(f.pos_hist[f.hist_idx]);
            f.pos_hist[f.hist_idx] = pos;
            f.hist_idx = (f.hist_idx + 1) % kVelTicks;
            bool touched = touch::touched(ch);

            if (auto_cal) {
                begin_cal(ch, f, raw, now);     /* fader slots only */
            }
            bool raw_dir;
            int16_t duty = step(ch, f, req[ch], t, raw, pos, vel, touched, now,
                                raw_dir);
            if (fault) {
                duty = 0;
            }
            motor::drive(ch, (f.cal.motor_inverted && !raw_dir) ? -duty : duty);

            st[ch] = ChannelStatus{ false, mute[ch], f.mode, raw, pos, f.target,
                                    duty, touched, f.cal };
        }
        auto_cal = false;

        if (cal_save) {
            cal_save = false;
            store();
        }
        if (fgen != seen_forget_gen) {
            seen_forget_gen = fgen;
            for (unsigned ch = 0; ch < kNumChannels; ch++) {
                motor::drive(ch, 0);
            }
            int res = storage_state == 0 ? storage::erase() : storage_state;
            post(EventType::CalErased, 0, uint16_t(-res));
        }

        Lock l(lock);
        for (unsigned ch = 0; ch < kNumChannels; ch++) {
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
    res = encoder::init();      /* after the motors: takes over pins of its slot */
    if (res != 0) {
        return res;
    }
    /* what status() reports until the control loop runs (boot may take
     * seconds): encoders are in use, faders not calibrated yet */
    for (unsigned ch = 0; ch < kNumChannels; ch++) {
        published[ch].encoder = is_encoder(ch);
        if (is_encoder(ch)) {
            published[ch].cal = Calibration{ 0, kRawMax, false, CalState::Ok };
        }
    }
    thread_create(stack, sizeof(stack), THREAD_PRIORITY_MAIN - 3,
                  0, control_thread, nullptr, "channels");
    return 0;
}

bool auto_cal_pending()
{
    return auto_cal_warning;
}

bool set_target(unsigned ch, uint16_t pos)
{
    if (ch >= kNumChannels) {
        return false;
    }
    Lock l(lock);
    if (!published[ch].cal.usable()) {
        return false;
    }
    requests[ch].target = pos > kPosMax ? kPosMax : pos;
    requests[ch].target_gen++;
    return true;
}

void drive_direct(unsigned ch, int16_t duty, uint32_t ms)
{
    if (ch >= kNumChannels) {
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

void set_mute(unsigned ch, bool on)
{
    if (ch < kNumChannels) {
        apply_mute(ch, on);
    }
}

void calibrate(unsigned ch)
{
    if (!is_fader(ch)) {
        return;
    }
    Lock l(lock);
    requests[ch].cal_gen++;
}

void calibrate_all()
{
    Lock l(lock);
    for (unsigned ch = 0; ch < kNumChannels; ch++) {
        if (is_fader(ch)) {
            requests[ch].cal_gen++;
        }
    }
}

void forget()
{
    Lock l(lock);
    forget_gen++;
}

unsigned count()
{
    Lock l(lock);
    unsigned n = 0;
    for (const auto &st : published) {
        n += st.cal.usable();
    }
    return n;
}

ChannelStatus status(unsigned ch)
{
    Lock l(lock);
    ch = ch < kNumChannels ? ch : 0;
    ChannelStatus st = published[ch];
    st.mute = muted[ch];        /* live: set_mute() is seen at once */
    return st;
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

} // namespace channels

} // namespace mixeer
