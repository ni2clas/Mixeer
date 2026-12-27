/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Bring-up shell commands for the channels (faders, encoders)
 *
 *   status                      table of all channels
 *   set <ch|all> <0..1023>      move fader(s) / set encoder value(s)
 *   mute <ch|all> [0|1]         show / set mute
 *   motor <ch> <duty> [ms]      raw motor drive, duty -1000..1000 (default 200 ms)
 *   cal <ch|all|forget>         calibrate (faders will move!) and store;
 *                               all = also detect the connected faders
 *   tune [kp_x16 kd dmin dband] show / set controller parameters
 *   watch <on|off>              print hand movements and encoder turns
 *
 * Component modules can add their own commands with SHELL_COMMAND()
 * (e.g. `sim` from fader_sim).
 */

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "shell.h"
#include "thread.h"

#include "mixeer/channel_control.hpp"
#include "mixeer/motor.hpp"
#include "mixeer/protocol.hpp"
#include "mixeer/shell_cmds.hpp"

namespace mixeer {

namespace {

volatile bool watch_moves = false;

bool parse_long(const char *s, long min, long max, long &out)
{
    char *end;
    out = strtol(s, &end, 0);
    return end != s && *end == '\0' && out >= min && out <= max;
}

/** Parses a channel or "all"; returns {first, last + 1} or {0, 0} */
struct Range { unsigned begin, end; };

Range parse_channels(const char *s)
{
    if (strcmp(s, "all") == 0) {
        return { 0, kNumChannels };
    }
    long ch;
    if (parse_long(s, 0, kNumChannels - 1, ch)) {
        return { unsigned(ch), unsigned(ch) + 1 };
    }
    printf("invalid channel '%s' (0..%u or all)\n", s, kNumChannels - 1);
    return { 0, 0 };
}

int cmd_status(int, char **)
{
    printf("%u of %u channels in use (%u fader slots, %u encoders)\n",
           channels::count(), kNumChannels, kNumFaderSlots, kNumEncoders);
    puts("ch kind  mute mode    raw   pos  tgt   duty touch calibration");
    for (unsigned ch = 0; ch < kNumChannels; ch++) {
        ChannelStatus s = channels::status(ch);
        if (s.encoder) {
            printf("%2u enc   %-4s                %4u                   -\n", ch,
                   s.mute ? "yes" : "no", s.pos);
            continue;
        }
        printf("%2u fader %-4s %-6s %4u  %4u %4u  %5d  %-3s  ", ch,
               s.mute ? "yes" : "no", to_string(s.mode), s.raw, s.pos,
               s.target, s.duty, s.touched ? "yes" : "no");
        if (s.cal.usable()) {
            printf("%u..%u%s\n", s.cal.raw_min, s.cal.raw_max,
                   s.cal.motor_inverted ? " motor-inverted" : "");
        }
        else {
            puts(to_string(s.cal.state));
        }
    }
    if (motor::fault()) {
        puts("motor driver FAULT active");
    }
    return 0;
}

int cmd_set(int argc, char **argv)
{
    long pos;
    if (argc != 3 || !parse_long(argv[2], 0, kPosMax, pos)) {
        printf("usage: %s <ch|all> <0..%u>\n", argv[0], kPosMax);
        return 1;
    }
    Range r = parse_channels(argv[1]);
    bool single = r.end - r.begin == 1;
    for (unsigned ch = r.begin; ch < r.end; ch++) {
        if (!channels::set_target(ch, pos) && single) {
            printf("channel %u: %s\n", ch, to_string(channels::status(ch).cal.state));
            return 1;
        }
    }
    return r.begin == r.end;
}

int cmd_motor(int argc, char **argv)
{
    long ch, duty, ms = 200;
    if ((argc != 3 && argc != 4) ||
        !parse_long(argv[1], 0, kNumChannels - 1, ch) ||
        !parse_long(argv[2], -kDutyMax, kDutyMax, duty) ||
        (argc == 4 && !parse_long(argv[3], 1, 5000, ms))) {
        printf("usage: %s <ch> <%d..%d> [ms, max 5000]\n", argv[0],
               -kDutyMax, kDutyMax);
        return 1;
    }
    if (!is_fader(ch)) {
        printf("channel %ld is an encoder: no motor\n", ch);
        return 1;
    }
    channels::drive_direct(ch, duty, ms);
    return 0;
}

int cmd_mute(int argc, char **argv)
{
    long on = -1;
    if ((argc != 2 && argc != 3) || (argc == 3 && !parse_long(argv[2], 0, 1, on))) {
        printf("usage: %s <ch|all> [0|1]\n", argv[0]);
        return 1;
    }
    Range r = parse_channels(argv[1]);
    for (unsigned ch = r.begin; ch < r.end; ch++) {
        if (on >= 0) {
            channels::set_mute(ch, on);
        }
        else {
            printf("channel %u: %s\n", ch, channels::status(ch).mute ? "muted" : "unmuted");
        }
    }
    return r.begin == r.end;
}

int cmd_cal(int argc, char **argv)
{
    if (argc != 2) {
        printf("usage: %s <ch|all|forget>\n", argv[0]);
        return 1;
    }
    if (strcmp(argv[1], "forget") == 0) {
        channels::forget();
        return 0;
    }
    if (strcmp(argv[1], "all") == 0) {
        channels::calibrate_all();
        return 0;
    }
    Range r = parse_channels(argv[1]);
    for (unsigned ch = r.begin; ch < r.end; ch++) {
        if (!is_fader(ch)) {
            printf("channel %u is an encoder: nothing to calibrate\n", ch);
            return 1;
        }
        channels::calibrate(ch);
    }
    return r.begin == r.end;
}

int cmd_tune(int argc, char **argv)
{
    Tuning t = channels::tuning();
    if (argc == 5) {
        long kp, kd, dmin, db;
        if (!parse_long(argv[1], 0, 10000, kp) || !parse_long(argv[2], 0, 10000, kd) ||
            !parse_long(argv[3], 0, kDutyMax, dmin) || !parse_long(argv[4], 0, 100, db)) {
            puts("invalid value");
            return 1;
        }
        t = Tuning{ int16_t(kp), int16_t(kd), int16_t(dmin), int16_t(db) };
        channels::set_tuning(t);
    }
    else if (argc != 1) {
        printf("usage: %s [kp_x16 kd duty_min deadband]\n", argv[0]);
        return 1;
    }
    printf("kp_x16=%d kd=%d duty_min=%d deadband=%d\n",
           t.kp_x16, t.kd, t.duty_min, t.deadband);
    return 0;
}

int cmd_watch(int argc, char **argv)
{
    if (argc != 2 || (strcmp(argv[1], "on") && strcmp(argv[1], "off"))) {
        printf("usage: %s <on|off>\n", argv[0]);
        return 1;
    }
    watch_moves = strcmp(argv[1], "on") == 0;
    return 0;
}

const shell_command_t commands[] = {
    { "status", "show all channels", cmd_status },
    { "set", "move fader / set value: set <ch|all> <0..1023>", cmd_set },
    { "mute", "show / set mute: mute <ch|all> [0|1]", cmd_mute },
    { "motor", "raw drive: motor <ch> <duty> [ms]", cmd_motor },
    { "cal", "calibrate + store: cal <ch|all|forget>", cmd_cal },
    { "tune", "controller: tune [kp_x16 kd duty_min deadband]", cmd_tune },
    { "watch", "print hand movements: watch <on|off>", cmd_watch },
    { nullptr, nullptr, nullptr },
};

char reporter_stack[THREAD_STACKSIZE_DEFAULT + THREAD_EXTRA_STACKSIZE_PRINTF];

/** Prints fader events; the companion protocol will replace this */
void *reporter_thread(void *)
{
    while (true) {
        Event ev = channels::wait_event();
        protocol::notify(ev);
        if (protocol::connected() && !watch_moves) {
            continue;       /* the app gets them; keep the console quiet */
        }
        switch (ev.type) {
        case EventType::Moved:
            if (watch_moves) {
                printf("moved %u %u\n", ev.ch, ev.value);
            }
            break;
        case EventType::SeekTimeout:
            printf("fader %u: target not reached, stopped at %u\n", ev.ch, ev.value);
            break;
        case EventType::CalDone: {
            ChannelStatus s = channels::status(ev.ch);
            printf("fader %u: calibrated, raw %u..%u%s\n", ev.ch, s.cal.raw_min,
                   s.cal.raw_max, s.cal.motor_inverted ? ", motor inverted" : "");
            break;
        }
        case EventType::CalFailed:
            printf("fader %u: calibration FAILED, no clean sweep between two end "
                   "stops (span %u raw; check motor wiring and supply)\n",
                   ev.ch, ev.value);
            break;
        case EventType::CalAbsent:
            printf("fader %u: not connected (reads %u, doesn't move)\n",
                   ev.ch, ev.value);
            break;
        case EventType::DriverFault:
            puts("motor driver fault: motors off");
            break;
        case EventType::CalLoaded:
            printf("calibration: loaded, %u fader(s) connected\n", ev.ch);
            break;
        case EventType::AutoCal:
            switch (AutoCalReason(ev.value)) {
            case AutoCalReason::NothingStored:
                puts("calibration: nothing stored");
                break;
            case AutoCalReason::OtherConfig:
                puts("calibration: stored one is for another configuration");
                break;
            case AutoCalReason::Mismatch:
                printf("calibration: fader %u doesn't match the stored values "
                       "(hardware changed?)\n", ev.ch);
                break;
            }
            puts("calibration: detecting and calibrating all faders, "
                 "KEEP HANDS OFF THE FADERS");
            break;
        case EventType::CalSaved:
            if (ev.value == 0) {
                printf("calibration: stored, %u fader(s) connected\n", ev.ch);
            }
            else if (ev.ch == 0) {
                puts("calibration: no fader found, nothing stored. Check the "
                     "wiring, then run 'cal all'");
            }
            else {
                printf("calibration: NOT stored (error %d), it is lost on reset\n",
                       -int(ev.value));
            }
            break;
        case EventType::MuteChanged:
            printf("channel %u: %s\n", ev.ch, ev.value ? "muted" : "unmuted");
            break;
        case EventType::CalErased:
            if (ev.value == 0) {
                puts("calibration: stored values erased, the next boot calibrates again");
            }
            else {
                printf("calibration: erase failed (error %d)\n", -int(ev.value));
            }
            break;
        }
    }
    return nullptr;
}

} // namespace

void start_reporter()
{
    thread_create(reporter_stack, sizeof(reporter_stack), THREAD_PRIORITY_MAIN - 1,
                  0, reporter_thread, nullptr, "report");
}

void run_shell()
{
    static char line[SHELL_DEFAULT_BUFSIZE];
    shell_run_forever(commands, line, sizeof(line));
}

void shell_line(char *line)
{
    shell_handle_input_line(commands, line);
}

} // namespace mixeer
