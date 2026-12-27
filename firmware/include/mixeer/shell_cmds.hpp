/*
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

namespace mixeer {

/** Start the thread that forwards channel events to the host protocol and,
 *  unless a host is connected, prints them */
void start_reporter();

/** Run the bring-up shell on stdio, never returns; only for links that
 *  don't read the console themselves */
void run_shell();

/** Execute one shell command line (for links that read the console) */
void shell_line(char *line);

} // namespace mixeer
