/*
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

namespace mixeer {

/** Start the thread that prints fader events */
void start_reporter();

/** Run the bring-up shell on stdio, never returns */
void run_shell();

} // namespace mixeer
