/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Simulated screen (native64): keeps the last frame, and the
 *          `screen` shell command prints it with Unicode half blocks
 */

#include <cstdio>
#include <cstring>

#include "mutex.h"

#include "mixeer/display.hpp"

namespace mixeer::display {

namespace {

uint8_t shown[kFrameBytes];
unsigned frames = 0;
mutex_t lock = MUTEX_INIT;

bool pixel(const uint8_t *f, unsigned x, unsigned y)
{
    return f[(y / 8) * kWidth + x] & (1u << (y % 8));
}

} // namespace

} // namespace mixeer::display

/** `screen` shell command (display_shell.c) */
extern "C" int mixeer_sim_screen(void)
{
    using namespace mixeer::display;
    static uint8_t f[kFrameBytes];
    mutex_lock(&lock);
    memcpy(f, shown, sizeof(f));
    unsigned n = frames;
    mutex_unlock(&lock);

    printf("+");
    for (unsigned x = 0; x < kWidth; x++) {
        putchar('-');
    }
    printf("+ frame %u\n", n);
    for (unsigned y = 0; y < kHeight; y += 2) {
        putchar('|');
        for (unsigned x = 0; x < kWidth; x++) {
            bool top = pixel(f, x, y), bottom = pixel(f, x, y + 1);
            fputs(top ? (bottom ? "█" : "▀") : (bottom ? "▄" : " "),
                  stdout);
        }
        puts("|");
    }
    printf("+");
    for (unsigned x = 0; x < kWidth; x++) {
        putchar('-');
    }
    puts("+");
    return 0;
}

namespace mixeer::display {

const char *name() { return "sim"; }

int init() { return 0; }

void show(const uint8_t *frame)
{
    mutex_lock(&lock);
    memcpy(shown, frame, kFrameBytes);
    frames++;
    mutex_unlock(&lock);
}

} // namespace mixeer::display
