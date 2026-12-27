/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Component interface: transport to the companion app
 *
 * Implementations: modules/link_<name>, selected with MIXEER_LINK. A link
 * moves whole protocol messages (CBOR, docs/protocol.md); byte stream links
 * frame them, packet links (BLE, UDP) send them as they are.
 */

#pragma once

#include <cstddef>
#include <cstdint>

namespace mixeer::link {

/** Largest message (unframed CBOR) a link must carry */
inline constexpr size_t kMaxMessage = 256;

/** Called from the link's receive thread with one complete, intact message */
using Handler = void (*)(const uint8_t *msg, size_t len);

const char *name();

/** Start receiving; returns 0 or -errno */
int start(Handler on_message);

/** Send one message; thread safe. Returns 0 or -errno */
int send(const uint8_t *msg, size_t len);

/** True if the link reads the console (stdio) itself and passes text lines
 *  to the shell, so nobody else may run the shell loop */
bool owns_console();

/** Quiet console: no prompt and no echo, set while an app is connected
 *  over a shared console. Links without a console ignore it. */
void set_quiet(bool quiet);

} // namespace mixeer::link
