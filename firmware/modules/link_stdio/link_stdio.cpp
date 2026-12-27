/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Protocol over the console (stdio), shared with the shell
 *
 * The console is the board's USB serial port. Frames and text share it
 * (docs/protocol.md, "Framing"):
 *
 *   0x00 | COBS(message | CRC-16/CCITT-FALSE, big endian) | 0x00
 *
 * One thread reads the console: bytes after a 0x00 form a frame up to the
 * next 0x00; all other bytes are text, whose lines go to the shell
 * (mixeer::shell_line()). Text never contains 0x00, so the two can't be
 * confused. Prompt and echo work like RIOT's shell (CONFIG_SHELL_NO_ECHO /
 * _NO_PROMPT), except in quiet mode.
 *
 * Sending writes a frame with a single stdio_write(). Text that other
 * threads print at the same moment can still end up inside a frame; the CRC
 * makes the host drop such a frame.
 */

#include <cerrno>
#include <cstdio>
#include <cstring>

#include "checksum/crc16_ccitt.h"
#include "kernel_defines.h"
#include "mutex.h"
#include "shell.h"
#include "stdio_base.h"
#include "thread.h"

#include "mixeer/link.hpp"
#include "mixeer/shell_cmds.hpp"

namespace mixeer::link {

namespace {

constexpr size_t kMaxPayload = kMaxMessage + 2;                 /* + CRC */
constexpr size_t kMaxEncoded = kMaxPayload + kMaxPayload / 254 + 1;

Handler handler = nullptr;
volatile bool quiet = false;
mutex_t tx_lock = MUTEX_INIT;

/** COBS encode @p len bytes of @p in to @p out; returns the encoded length */
size_t cobs_encode(const uint8_t *in, size_t len, uint8_t *out)
{
    size_t code_pos = 0, o = 1;
    uint8_t code = 1;
    for (size_t i = 0; i < len; i++) {
        if (in[i] == 0) {
            out[code_pos] = code;
            code_pos = o++;
            code = 1;
            continue;
        }
        out[o++] = in[i];
        if (++code == 0xff) {
            out[code_pos] = code;
            code_pos = o++;
            code = 1;
        }
    }
    out[code_pos] = code;
    return o;
}

/** COBS decode in place; returns the decoded length or -1 if malformed */
int cobs_decode(uint8_t *buf, size_t len)
{
    size_t i = 0, o = 0;
    while (i < len) {
        uint8_t code = buf[i++];
        if (code == 0 || i + code - 1 > len) {
            return -1;
        }
        for (uint8_t k = 1; k < code; k++) {
            buf[o++] = buf[i++];
        }
        if (code != 0xff && i < len) {
            buf[o++] = 0;
        }
    }
    return int(o);
}

void deliver(uint8_t *frame, size_t len)
{
    int n = cobs_decode(frame, len);
    if (n < 3 || size_t(n) > kMaxPayload) {
        return;
    }
    uint16_t crc = (uint16_t(frame[n - 2]) << 8) | frame[n - 1];
    if (crc16_ccitt_false_calc(frame, n - 2) != crc) {
        return;
    }
    if (handler) {
        handler(frame, n - 2);
    }
}

void prompt()
{
    if (!quiet && !IS_ACTIVE(CONFIG_SHELL_NO_PROMPT) && !IS_ACTIVE(SHELL_NO_PROMPT)) {
        fputs("> ", stdout);
    }
    fflush(stdout);
}

void echo(const char *s)
{
    if (!quiet && !IS_ACTIVE(CONFIG_SHELL_NO_ECHO) && !IS_ACTIVE(SHELL_NO_ECHO)) {
        fputs(s, stdout);
        fflush(stdout);
    }
}

char rx_stack[THREAD_STACKSIZE_DEFAULT + THREAD_EXTRA_STACKSIZE_PRINTF + 1024];

void *rx_thread(void *)
{
    enum class State { Text, Frame, Discard } st = State::Text;
    static uint8_t frame[kMaxEncoded];
    static char line[SHELL_DEFAULT_BUFSIZE];
    size_t flen = 0, llen = 0;
    bool line_too_long = false;
    char last = 0;

    prompt();
    while (true) {
        uint8_t buf[32];
        ssize_t n = stdio_read(buf, sizeof(buf));
        for (ssize_t i = 0; i < n; i++) {
            uint8_t c = buf[i];

            if (st != State::Text) {
                if (c != 0) {
                    if (st == State::Frame && flen < sizeof(frame)) {
                        frame[flen++] = c;
                    }
                    else {
                        st = State::Discard;    /* too long: drop until 0x00 */
                    }
                }
                else if (flen > 0 || st == State::Discard) {
                    if (st == State::Frame) {
                        deliver(frame, flen);
                    }
                    flen = 0;
                    st = State::Text;
                }
                /* 0x00 right after 0x00: still waiting for the frame */
                continue;
            }

            if (c == 0) {
                st = State::Frame;
                flen = 0;
                continue;
            }
            if (c == '\r' || c == '\n') {
                bool crlf = c == '\n' && last == '\r';
                last = c;
                if (crlf) {
                    continue;
                }
                echo("\r\n");
                line[llen] = '\0';
                if (line_too_long) {
                    puts("shell: line too long");
                }
                else if (llen > 0) {
                    quiet = false;      /* someone types: back to a terminal */
                    shell_line(line);
                }
                llen = 0;
                line_too_long = false;
                prompt();
                continue;
            }
            last = c;
            if (c == '\b' || c == 0x7f) {
                if (llen > 0) {
                    llen--;
                    echo("\b \b");
                }
                continue;
            }
            if (llen + 1 < sizeof(line)) {
                line[llen++] = char(c);
                char s[2] = { char(c), '\0' };
                echo(s);
            }
            else {
                line_too_long = true;
            }
        }
    }
    return nullptr;
}

} // namespace

const char *name() { return "stdio"; }

int start(Handler on_message)
{
    handler = on_message;
    kernel_pid_t pid = thread_create(rx_stack, sizeof(rx_stack),
                                     THREAD_PRIORITY_MAIN - 1, 0, rx_thread,
                                     nullptr, "link");
    return pid > 0 ? 0 : -EIO;
}

int send(const uint8_t *msg, size_t len)
{
    if (len > kMaxMessage) {
        return -EMSGSIZE;
    }
    static uint8_t payload[kMaxPayload];
    static uint8_t out[kMaxEncoded + 2];

    mutex_lock(&tx_lock);
    memcpy(payload, msg, len);
    uint16_t crc = crc16_ccitt_false_calc(msg, len);
    payload[len] = crc >> 8;
    payload[len + 1] = crc & 0xff;
    out[0] = 0;
    size_t n = cobs_encode(payload, len + 2, out + 1);
    out[n + 1] = 0;
    fflush(stdout);         /* pending text first, not inside the frame */
    stdio_write(out, n + 2);
    mutex_unlock(&tx_lock);
    return 0;
}

bool owns_console() { return true; }

void set_quiet(bool on) { quiet = on; }

} // namespace mixeer::link
