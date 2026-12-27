/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Component interface: monochrome screen
 *
 * Implementations: modules/display_<name>, selected with MIXEER_DISPLAY.
 * The screen is 128 x 64 pixels; the picture is drawn by ui.cpp into a
 * frame buffer and handed over whole.
 */

#pragma once

#include <cstddef>
#include <cstdint>

namespace mixeer::display {

inline constexpr unsigned kWidth = 128;
inline constexpr unsigned kHeight = 64;

/** Frame buffer size: kHeight / 8 pages of kWidth bytes, one byte is a
 *  column of 8 pixels with bit 0 at the top (SSD1306 page layout) */
inline constexpr size_t kFrameBytes = kWidth * kHeight / 8;

const char *name();

/** Set up and switch on the screen; -ENODEV if none answers */
int init();

/** Show a frame (kFrameBytes); only call after init() returned 0 */
void show(const uint8_t *frame);

} // namespace mixeer::display
