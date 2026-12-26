/*
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include "mutex.h"

namespace mixeer {

/** RAII guard for a RIOT mutex */
class Lock {
public:
    explicit Lock(mutex_t &m) : m_(m) { mutex_lock(&m_); }
    ~Lock() { mutex_unlock(&m_); }
    Lock(const Lock &) = delete;
    Lock &operator=(const Lock &) = delete;

private:
    mutex_t &m_;
};

} // namespace mixeer
