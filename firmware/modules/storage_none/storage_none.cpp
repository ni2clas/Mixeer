/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   No persistent storage: nothing survives a reset, so the faders
 *          are calibrated on every boot
 */

#include <cerrno>

#include "mixeer/storage.hpp"

namespace mixeer::storage {

const char *name() { return "none"; }
int init() { return 0; }
int load(void *, size_t) { return -ENOENT; }
int save(const void *, size_t) { return -ENOTSUP; }
int erase() { return 0; }

} // namespace mixeer::storage
