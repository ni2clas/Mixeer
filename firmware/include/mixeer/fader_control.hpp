/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Position control for all motorized faders
 *
 * A 1 kHz thread samples every fader and runs one state machine each:
 *
 *   Idle       motor coasting. New target -> Seek. Touch, or the knob
 *              drifting away from the target (no touch sensor) -> Manual.
 *   Seek       PD controller drives to the target. Touch -> Manual,
 *              settled in the deadband -> Idle, timeout -> Idle + event.
 *   Manual     motor coasting, the user owns the fader: its position
 *              becomes the target and is reported (Moved events).
 *              Released and still for a while -> Idle.
 *   Direct     raw duty for a limited time (bring-up / wiring checks).
 *   Calibrate  drive to both end stops, learn the ADC span and whether the
 *              motor is wired reversed.
 *
 * All public methods are thread safe.
 */

#pragma once

#include <cstdint>

#include "mixeer/config.hpp"

namespace mixeer {

enum class Mode : uint8_t { Idle, Seek, Manual, Direct, Calibrate };

const char *to_string(Mode mode);

/** Maps raw ADC readings to positions 0..kPosMax */
struct Calibration {
    uint16_t raw_min = 0;
    uint16_t raw_max = kRawMax;
    bool motor_inverted = false;    /**< +duty moves the knob down */
    bool valid = false;             /**< false: defaults, not measured */
};

/** Controller parameters, tunable at run time */
struct Tuning {
    int16_t kp_x16 = 96;    /**< duty per count of error, x16 */
    int16_t kd = 25;        /**< duty per count/4 ms of speed (damping) */
    /** least duty that still moves the fader; 850 is what Adafruit 5466
     *  faders on a 5 V DRV8833 supply need (lower it for 6..10 V) */
    int16_t duty_min = 850;
    int16_t deadband = 3;   /**< counts: close enough to the target */
};

struct FaderStatus {
    Mode mode;
    uint16_t raw;           /**< filtered ADC reading */
    uint16_t pos;           /**< 0..kPosMax */
    uint16_t target;        /**< 0..kPosMax */
    int16_t duty;           /**< last motor duty */
    bool touched;
    Calibration cal;
};

enum class EventType : uint16_t {
    Moved = 0x4d00,         /**< moved by hand, value = position */
    SeekTimeout,            /**< target not reached, value = position */
    CalDone,                /**< value = raw span */
    CalFailed,              /**< value = raw span (fader didn't move far) */
    DriverFault,            /**< motor stage reports a fault, all motors off */
};

struct Event {
    EventType type;
    uint8_t ch;
    uint16_t value;
};

namespace faders {

/** Initialize position sensing and motors, start the control thread;
 *  returns 0 or -errno */
int start();

/** Move fader @p ch to @p pos (0..kPosMax) */
void set_target(unsigned ch, uint16_t pos);

/** Drive the motor of @p ch with @p duty for @p ms, bypassing the loop */
void drive_direct(unsigned ch, int16_t duty, uint32_t ms);

/** Start end-stop calibration of fader @p ch */
void calibrate(unsigned ch);

FaderStatus status(unsigned ch);

Tuning tuning();
void set_tuning(const Tuning &t);

/** Block until the next event (Moved events are produced only by the
 *  control loop and are dropped if nobody reads them in time) */
Event wait_event();

} // namespace faders

} // namespace mixeer
