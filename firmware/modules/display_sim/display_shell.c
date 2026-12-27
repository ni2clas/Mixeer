/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   `screen` shell command of the simulated screen (C: SHELL_COMMAND
 *          uses designated initializers)
 */

#include "shell.h"

int mixeer_sim_screen(void);

static int cmd_screen(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    return mixeer_sim_screen();
}

SHELL_COMMAND(screen, "print the simulated screen", cmd_screen);
