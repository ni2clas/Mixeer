/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   fader_sim: simulated motorized faders (BOARD=native64)
 *
 * Shared physics behind motor_sim, position_sim and touch_sim. Models what
 * matters for the control loop: stiction (no motion below a minimum duty),
 * a first order motor lag, end stops, ADC noise, and a finger that holds
 * the knob. Parameters: the target's fader_sim_params.hpp, in mixeer::sim:
 *
 *   kEndLow, kEndHigh  raw readings at the two end stops
 *   kSpeed             raw counts per second at full duty
 *   kStictionDuty      least duty that moves the fader
 *   kLagUs             motor + mechanics time constant
 *   kNoise             ADC noise, +- raw counts
 *   kInverted          std::array<bool, kMaxChannels>: motor wired backwards
 *
 * Shell (registered by this module):
 *   sim touch <ch> <0|1>   finger on / off the knob
 *   sim move <ch> <pos>    drag the fader by hand to 0..1023
 */

#pragma once

#include <cstdint>

namespace mixeer::sim {

/** Idempotent, called by each of the *_sim modules */
void init();

uint16_t read_raw(unsigned ch);
void drive(unsigned ch, int16_t duty);

void touch(unsigned ch, bool on);
void move(unsigned ch, uint16_t pos);
bool touched(unsigned ch);

/* encoders (encoder_sim) */
void turn(unsigned ch, int detents);
void press(unsigned ch);
int take_detents(unsigned ch);
bool pressed(unsigned ch);

} // namespace mixeer::sim
