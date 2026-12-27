/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Host protocol (docs/protocol.md): CBOR messages over a link
 */

#pragma once

#include "mixeer/channel_control.hpp"

namespace mixeer::protocol {

inline constexpr unsigned kVersion = 1;

/** Start the link and answer requests; returns 0 or -errno */
int start();

/** True once a host said HELLO: channel events go to it as notifications */
bool connected();

/** Forward a channel event to the host (if connected) */
void notify(const Event &ev);

} // namespace mixeer::protocol
