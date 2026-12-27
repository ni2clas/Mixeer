/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   What the screen shows: startup animation, then the channels
 */

#pragma once

namespace mixeer::ui {

/** Start the screen thread; returns 0, or -ENODEV without a screen */
int start();

} // namespace mixeer::ui
