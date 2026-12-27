/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Component interface: persistent storage for one settings record
 *
 * Implementations: modules/storage_<name>, selected with MIXEER_STORAGE.
 * The record is opaque to the storage; its owner versions its contents.
 * save() is rare (after a calibration), so wear doesn't matter, but it can
 * stall the whole CPU for a sector erase (~50..100 ms on SPI flash): call
 * it with all motors stopped.
 */

#pragma once

#include <cstddef>

namespace mixeer::storage {

/** Largest record save() accepts */
inline constexpr size_t kMaxRecord = 240;

const char *name();

/** Returns 0 or -errno */
int init();

/** Copy the newest intact record into @p data.
 *  Returns 0, -ENOENT (nothing stored) or -EINVAL (stored size != @p len) */
int load(void *data, size_t len);

/** Store @p data as the newest record; returns 0 or -errno */
int save(const void *data, size_t len);

/** Forget everything stored; returns 0 or -errno */
int erase();

} // namespace mixeer::storage
