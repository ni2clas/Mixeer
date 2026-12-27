/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   No screen
 */

#include <cerrno>

#include "mixeer/display.hpp"

namespace mixeer::display {

const char *name() { return "none"; }

int init() { return -ENODEV; }

void show(const uint8_t *) {}

} // namespace mixeer::display
