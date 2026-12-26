/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   `sim` shell command, registered via SHELL_COMMAND (XFA), so the
 *          application needn't know about the simulator
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "shell.h"

unsigned mixeer_sim_channels(void);
void mixeer_sim_touch(unsigned ch, int on);
void mixeer_sim_move(unsigned ch, unsigned pos);

static int parse(const char *s, long max, long *out)
{
    char *end;
    *out = strtol(s, &end, 0);
    return end != s && *end == '\0' && *out >= 0 && *out <= max;
}

static int cmd_sim(int argc, char **argv)
{
    long ch, val;
    if (argc == 4 && parse(argv[2], mixeer_sim_channels() - 1, &ch)) {
        if (strcmp(argv[1], "touch") == 0 && parse(argv[3], 1, &val)) {
            mixeer_sim_touch(ch, val);
            return 0;
        }
        if (strcmp(argv[1], "move") == 0 && parse(argv[3], 1023, &val)) {
            mixeer_sim_move(ch, val);
            return 0;
        }
    }
    printf("usage: %s touch <ch> <0|1> | %s move <ch> <0..1023>\n", argv[0], argv[0]);
    return 1;
}

SHELL_COMMAND(sim, "simulate a hand: sim touch|move <ch> <val>", cmd_sim);
