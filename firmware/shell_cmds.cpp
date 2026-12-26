/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Bring-up shell commands for the faders
 *
 *   status                      table of all faders
 *   set <ch|all> <0..1023>      move fader(s)
 *   motor <ch> <duty> [ms]      raw motor drive, duty -1000..1000 (default 200 ms)
 *   cal <ch|all>                calibrate end stops (faders will move!)
 *   tune [kp_x16 kd dmin dband] show / set controller parameters
 *   watch <on|off>              print hand movements
 *   sim touch <ch> <0|1>        (native64) finger on / off the knob
 *   sim move <ch> <0..1023>     (native64) drag fader by hand
 */

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "shell.h"
#include "thread.h"

#include "mixeer/fader_control.hpp"
#include "mixeer/fader_io.hpp"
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
        return { 0, kNumFaders };
    }
    long ch;
    if (parse_long(s, 0, kNumFaders - 1, ch)) {
        return { unsigned(ch), unsigned(ch) + 1 };
    }
    printf("invalid channel '%s' (0..%u or all)\n", s, kNumFaders - 1);
    return { 0, 0 };
}

int cmd_status(int, char **)
{
    puts("ch mode    raw   pos  tgt   duty touch calibration");
    for (unsigned ch = 0; ch < kNumFaders; ch++) {
        FaderStatus s = faders::status(ch);
        printf("%2u %-6s %4u  %4u %4u  %5d  %-3s  %u..%u%s%s\n", ch,
               to_string(s.mode), s.raw, s.pos, s.target, s.duty,
               s.touched ? "yes" : "no", s.cal.raw_min, s.cal.raw_max,
               s.cal.motor_inverted ? " motor-inverted" : "",
               s.cal.valid ? "" : " (default)");
    }
    if (io::driver_fault()) {
        puts("DRV8833 FAULT active");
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
    for (unsigned ch = r.begin; ch < r.end; ch++) {
        faders::set_target(ch, pos);
    }
    return r.begin == r.end;
}

int cmd_motor(int argc, char **argv)
{
    long ch, duty, ms = 200;
    if ((argc != 3 && argc != 4) ||
        !parse_long(argv[1], 0, kNumFaders - 1, ch) ||
        !parse_long(argv[2], -kDutyMax, kDutyMax, duty) ||
        (argc == 4 && !parse_long(argv[3], 1, 5000, ms))) {
        printf("usage: %s <ch> <%d..%d> [ms, max 5000]\n", argv[0],
               -kDutyMax, kDutyMax);
        return 1;
    }
    faders::drive_direct(ch, duty, ms);
    return 0;
}

int cmd_cal(int argc, char **argv)
{
    if (argc != 2) {
        printf("usage: %s <ch|all>\n", argv[0]);
        return 1;
    }
    Range r = parse_channels(argv[1]);
    for (unsigned ch = r.begin; ch < r.end; ch++) {
        faders::calibrate(ch);
    }
    return r.begin == r.end;
}

int cmd_tune(int argc, char **argv)
{
    Tuning t = faders::tuning();
    if (argc == 5) {
        long kp, kd, dmin, db;
        if (!parse_long(argv[1], 0, 10000, kp) || !parse_long(argv[2], 0, 10000, kd) ||
            !parse_long(argv[3], 0, kDutyMax, dmin) || !parse_long(argv[4], 0, 100, db)) {
            puts("invalid value");
            return 1;
        }
        t = Tuning{ int16_t(kp), int16_t(kd), int16_t(dmin), int16_t(db) };
        faders::set_tuning(t);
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

#if MIXEER_SIM
int cmd_sim(int argc, char **argv)
{
    long ch, val;
    if (argc == 4 && parse_long(argv[2], 0, kNumFaders - 1, ch)) {
        if (strcmp(argv[1], "touch") == 0 && parse_long(argv[3], 0, 1, val)) {
            sim::touch(ch, val);
            return 0;
        }
        if (strcmp(argv[1], "move") == 0 && parse_long(argv[3], 0, kPosMax, val)) {
            sim::move(ch, val);
            return 0;
        }
    }
    printf("usage: %s touch <ch> <0|1> | %s move <ch> <0..%u>\n",
           argv[0], argv[0], kPosMax);
    return 1;
}
#endif

const shell_command_t commands[] = {
    { "status", "show all faders", cmd_status },
    { "set", "move fader: set <ch|all> <0..1023>", cmd_set },
    { "motor", "raw drive: motor <ch> <duty> [ms]", cmd_motor },
    { "cal", "calibrate end stops: cal <ch|all>", cmd_cal },
    { "tune", "controller: tune [kp_x16 kd duty_min deadband]", cmd_tune },
    { "watch", "print hand movements: watch <on|off>", cmd_watch },
#if MIXEER_SIM
    { "sim", "simulate a hand: sim touch|move <ch> <val>", cmd_sim },
#endif
    { nullptr, nullptr, nullptr },
};

char reporter_stack[THREAD_STACKSIZE_DEFAULT + THREAD_EXTRA_STACKSIZE_PRINTF];

/** Prints fader events; the companion protocol will replace this */
void *reporter_thread(void *)
{
    while (true) {
        Event ev = faders::wait_event();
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
            FaderStatus s = faders::status(ev.ch);
            printf("fader %u: calibrated, raw %u..%u%s\n", ev.ch, s.cal.raw_min,
                   s.cal.raw_max, s.cal.motor_inverted ? ", motor inverted" : "");
            break;
        }
        case EventType::CalFailed:
            printf("fader %u: calibration failed, moved only %u raw counts "
                   "(check motor wiring and supply)\n", ev.ch, ev.value);
            break;
        case EventType::DriverFault:
            puts("DRV8833 fault: motors off");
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

} // namespace mixeer
