/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Component interface: rotary encoders with push button
 *
 * Implementations: modules/encoder_<name>, selected with MIXEER_ENCODER
 * ("none" automatically when MIXEER_ENCODERS is empty). Only the slots in
 * kEncoderMask are encoders; the functions return 0 / false for others.
 */

#pragma once

namespace mixeer::encoder {

const char *name();

/** Set up the encoder slots; call after motor::init() (encoders take over
 *  pins of their slot that the motor driver may have claimed).
 *  Returns 0 or -errno */
int init();

/** Detents turned on slot @p ch since the last call, clockwise positive */
int take_detents(unsigned ch);

/** Raw push button state of slot @p ch (true = pressed), not debounced */
bool pressed(unsigned ch);

} // namespace mixeer::encoder
