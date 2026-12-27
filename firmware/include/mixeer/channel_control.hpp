/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   All channels: motorized faders and rotary encoders
 *
 * Every channel slot holds a fader or an encoder (MIXEER_ENCODERS, see
 * mixeer/slots.h). Both have a position 0..kPosMax and a mute state, so a
 * host treats them the same way:
 *
 *   fader    set_target() moves the knob; moving it by hand reports Moved.
 *   encoder  set_target() just sets the value (nothing to move); turning
 *            it changes the value and reports Moved. Its push button
 *            toggles the channel's mute (MuteChanged).
 *
 * A 1 kHz thread samples every channel. Encoders need no state machine;
 * every fader runs one:
 *
 *   Idle       motor coasting. New target -> Seek. Touch, or the knob
 *              drifting away from the target (no touch sensor) -> Manual.
 *   Seek       PD controller drives to the target. Touch -> Manual,
 *              settled in the deadband -> Idle, timeout -> Idle + event.
 *   Manual     motor coasting, the user owns the fader: its position
 *              becomes the target and is reported (Moved events).
 *              Released and still for a while -> Idle.
 *   Direct     raw duty for a limited time (bring-up / wiring checks).
 *   Calibrate  check the input isn't floating, drive to both end stops,
 *              learn the ADC span and whether the motor is wired reversed.
 *              A slot whose fader doesn't move is "not connected".
 *
 * Fader slots: which ones have a fader is detected by calibrating them.
 * Fader slots without a usable calibration are ignored (no seeking, no
 * hand movement events); `motor` still works on them for wiring checks.
 * Encoder slots can't be detected (an encoder does nothing on its own):
 * they are always in use.
 *
 * Boot: the stored calibration (storage component) is loaded and checked
 * against the current readings. If nothing is stored, it was made for
 * another configuration, or a reading doesn't fit, all slots are calibrated
 * automatically and the result is stored. See README.md, "Calibration".
 *
 * All public methods are thread safe.
 */

#pragma once

#include <cstdint>

#include "mixeer/config.hpp"

namespace mixeer {

enum class Mode : uint8_t { Idle, Seek, Manual, Direct, Calibrate };

const char *to_string(Mode mode);

enum class CalState : uint8_t {
    None,       /**< not calibrated yet */
    Ok,         /**< fader connected and calibrated */
    Absent,     /**< nothing moved: no fader in this slot (or no motor drive) */
    Failed,     /**< moved, but no clean sweep between two end stops */
};

const char *to_string(CalState state);

/** Maps raw ADC readings to positions 0..kPosMax */
struct Calibration {
    uint16_t raw_min = 0;
    uint16_t raw_max = kRawMax;
    bool motor_inverted = false;    /**< +duty moves the knob down */
    CalState state = CalState::None;

    bool usable() const { return state == CalState::Ok; }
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

struct ChannelStatus {
    bool encoder;           /**< slot holds an encoder, not a fader */
    bool mute;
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
    CalAbsent,              /**< no fader in slot ch, value = its reading */
    CalLoaded,              /**< boot: stored calibration ok, ch = faders */
    AutoCal,                /**< boot: calibrating all slots now,
                                 value = AutoCalReason, ch = slot (Mismatch) */
    CalSaved,               /**< ch = connected faders, value = 0 or -errno */
    CalErased,              /**< stored calibration erased, value = 0 or -errno */
    MuteChanged,            /**< value = 1 muted, 0 unmuted */
};

enum class AutoCalReason : uint16_t {
    NothingStored,          /**< first boot (or after `cal forget`) */
    OtherConfig,            /**< stored for another board / fader slots */
    Mismatch,               /**< a reading doesn't fit the stored values */
};

struct Event {
    EventType type;
    uint8_t ch;
    uint16_t value;
};

namespace channels {

/** Initialize position sensing and motors, start the control thread;
 *  returns 0 or -errno */
int start();

/** Move fader @p ch to @p pos (0..kPosMax), or set the value of encoder
 *  @p ch; false if it is a fader slot without a usable calibration
 *  (nothing connected, or not calibrated) */
bool set_target(unsigned ch, uint16_t pos);

/** True while the faders are about to calibrate by themselves (the warning
 *  time before the boot calibration, kAutoCalDelayMs) */
bool auto_cal_pending();

/** Mute or unmute channel @p ch (the mute LED follows) */
void set_mute(unsigned ch, bool on);

/** Drive the motor of @p ch with @p duty for @p ms, bypassing the loop */
void drive_direct(unsigned ch, int16_t duty, uint32_t ms);

/** Start calibration of fader slot @p ch (encoder slots: nothing to do);
 *  the result is stored once all calibrations that are running have
 *  finished */
void calibrate(unsigned ch);

/** Calibrate every fader slot: detects which ones have a fader */
void calibrate_all();

/** Erase the stored calibration (the next boot calibrates again) */
void forget();

/** Number of channels in use: connected (calibrated) faders + encoders */
unsigned count();

ChannelStatus status(unsigned ch);

Tuning tuning();
void set_tuning(const Tuning &t);

/** Block until the next event (Moved events are produced only by the
 *  control loop and are dropped if nobody reads them in time) */
Event wait_event();

} // namespace channels

} // namespace mixeer
