/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Raw fader hardware access: wiper ADC and motor bridge
 *
 * Implemented by fader_io.cpp (ADC + DRV8833 from the board pin map) and
 * fader_io_sim.cpp (BOARD=native64). Only the control loop calls these.
 */

#pragma once

#include <cstdint>

namespace mixeer::io {

/** Set up ADC lines, PWM devices and bridges; returns 0 or -errno */
int init();

/** Raw wiper reading, 0..kAdcMax */
uint16_t read_raw(unsigned ch);

/** Motor duty -kDutyMax..kDutyMax in raw bridge direction, 0 = coast */
void drive(unsigned ch, int16_t duty);

/** Wake (true) or sleep (false) all DRV8833s, no-op without nSLEEP pin */
void enable_drivers(bool on);

/** True while any DRV8833 reports a fault (overcurrent, overheating, UVLO) */
bool driver_fault();

} // namespace mixeer::io

#if MIXEER_SIM
namespace mixeer::sim {

/** Put a finger on fader @p ch (holds it against the motor) */
void touch(unsigned ch, bool on);

/** Move fader @p ch by hand to position @p pos (0..kPosMax) */
void move(unsigned ch, uint16_t pos);

bool touched(unsigned ch);

} // namespace mixeer::sim
#endif
