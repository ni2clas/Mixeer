/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Screen contents (128 x 64, monochrome)
 *
 * Startup: the faders of a little mixer slide up and down while the name
 * drops in, about 1.6 s. Then the channel screen, redrawn at up to 20 Hz
 * and only sent when something changed:
 *
 *     MIXEER                 USB      header; USB = companion app connected
 *     ----------------------------
 *      |   |   []  |   ##  ##        one column per slot:
 *     []   |   |   |   ##  ##          fader: track with knob at its position,
 *      |  []   |   -   ##  ##            tick = target while it seeks
 *      |   |   |       ##  ##          encoder: level bar
 *      0   1   2   3  [4]  5           label; inverted = muted
 *
 * A muted channel's knob or bar is drawn hollow. Fader slots not in use
 * show "-" (nothing connected), "!" (calibration failed) or "?" (not
 * calibrated yet). While faders calibrate, a "HANDS OFF" box covers the
 * screen.
 */

#include <cctype>
#include <cerrno>
#include <cstring>

#include "thread.h"
#include "ztimer.h"

#include "mixeer/channel_control.hpp"
#include "mixeer/config.hpp"
#include "mixeer/display.hpp"
#include "mixeer/protocol.hpp"
#include "mixeer/ui.hpp"

namespace mixeer::ui {

namespace {

using display::kHeight;
using display::kWidth;

/* 5x7 font, ASCII 0x20..0x5F, one byte per column, bit 0 at the top */
constexpr uint8_t kFont[][5] = {
    {0x00,0x00,0x00,0x00,0x00}, {0x00,0x00,0x5F,0x00,0x00}, /*   ! */
    {0x00,0x07,0x00,0x07,0x00}, {0x14,0x7F,0x14,0x7F,0x14}, /* " # */
    {0x24,0x2A,0x7F,0x2A,0x12}, {0x23,0x13,0x08,0x64,0x62}, /* $ % */
    {0x36,0x49,0x55,0x22,0x50}, {0x00,0x05,0x03,0x00,0x00}, /* & ' */
    {0x00,0x1C,0x22,0x41,0x00}, {0x00,0x41,0x22,0x1C,0x00}, /* ( ) */
    {0x14,0x08,0x3E,0x08,0x14}, {0x08,0x08,0x3E,0x08,0x08}, /* * + */
    {0x00,0x50,0x30,0x00,0x00}, {0x08,0x08,0x08,0x08,0x08}, /* , - */
    {0x00,0x60,0x60,0x00,0x00}, {0x20,0x10,0x08,0x04,0x02}, /* . / */
    {0x3E,0x51,0x49,0x45,0x3E}, {0x00,0x42,0x7F,0x40,0x00}, /* 0 1 */
    {0x42,0x61,0x51,0x49,0x46}, {0x21,0x41,0x45,0x4B,0x31}, /* 2 3 */
    {0x18,0x14,0x12,0x7F,0x10}, {0x27,0x45,0x45,0x45,0x39}, /* 4 5 */
    {0x3C,0x4A,0x49,0x49,0x30}, {0x01,0x71,0x09,0x05,0x03}, /* 6 7 */
    {0x36,0x49,0x49,0x49,0x36}, {0x06,0x49,0x49,0x29,0x1E}, /* 8 9 */
    {0x00,0x36,0x36,0x00,0x00}, {0x00,0x56,0x36,0x00,0x00}, /* : ; */
    {0x08,0x14,0x22,0x41,0x00}, {0x14,0x14,0x14,0x14,0x14}, /* < = */
    {0x00,0x41,0x22,0x14,0x08}, {0x02,0x01,0x51,0x09,0x06}, /* > ? */
    {0x32,0x49,0x79,0x41,0x3E}, {0x7E,0x11,0x11,0x11,0x7E}, /* @ A */
    {0x7F,0x49,0x49,0x49,0x36}, {0x3E,0x41,0x41,0x41,0x22}, /* B C */
    {0x7F,0x41,0x41,0x22,0x1C}, {0x7F,0x49,0x49,0x49,0x41}, /* D E */
    {0x7F,0x09,0x09,0x09,0x01}, {0x3E,0x41,0x49,0x49,0x7A}, /* F G */
    {0x7F,0x08,0x08,0x08,0x7F}, {0x00,0x41,0x7F,0x41,0x00}, /* H I */
    {0x20,0x40,0x41,0x3F,0x01}, {0x7F,0x08,0x14,0x22,0x41}, /* J K */
    {0x7F,0x40,0x40,0x40,0x40}, {0x7F,0x02,0x0C,0x02,0x7F}, /* L M */
    {0x7F,0x04,0x08,0x10,0x7F}, {0x3E,0x41,0x41,0x41,0x3E}, /* N O */
    {0x7F,0x09,0x09,0x09,0x06}, {0x3E,0x41,0x51,0x21,0x5E}, /* P Q */
    {0x7F,0x09,0x19,0x29,0x46}, {0x46,0x49,0x49,0x49,0x31}, /* R S */
    {0x01,0x01,0x7F,0x01,0x01}, {0x3F,0x40,0x40,0x40,0x3F}, /* T U */
    {0x1F,0x20,0x40,0x20,0x1F}, {0x3F,0x40,0x38,0x40,0x3F}, /* V W */
    {0x63,0x14,0x08,0x14,0x63}, {0x07,0x08,0x70,0x08,0x07}, /* X Y */
    {0x61,0x51,0x49,0x45,0x43}, {0x00,0x7F,0x41,0x41,0x00}, /* Z [ */
    {0x02,0x04,0x08,0x10,0x20}, {0x00,0x41,0x41,0x7F,0x00}, /* \ ] */
    {0x04,0x02,0x01,0x02,0x04}, {0x40,0x40,0x40,0x40,0x40}, /* ^ _ */
};

/* sin(i * 2 pi / 32) * 127 */
constexpr int8_t kSin[32] = {
    0, 25, 49, 71, 90, 106, 117, 125, 127, 125, 117, 106, 90, 71, 49, 25,
    0, -25, -49, -71, -90, -106, -117, -125, -127, -125, -117, -106, -90, -71, -49, -25,
};

class Canvas {
public:
    uint8_t fb[display::kFrameBytes];

    void clear() { memset(fb, 0, sizeof(fb)); }

    void px(int x, int y, bool on = true)
    {
        if (x < 0 || y < 0 || x >= int(kWidth) || y >= int(kHeight)) {
            return;
        }
        uint8_t &b = fb[(y / 8) * kWidth + x];
        b = on ? b | (1u << (y % 8)) : b & ~(1u << (y % 8));
    }

    void fill(int x, int y, int w, int h, bool on = true)
    {
        for (int j = y; j < y + h; j++) {
            for (int i = x; i < x + w; i++) {
                px(i, j, on);
            }
        }
    }

    void rect(int x, int y, int w, int h, bool on = true)
    {
        fill(x, y, w, 1, on);
        fill(x, y + h - 1, w, 1, on);
        fill(x, y, 1, h, on);
        fill(x + w - 1, y, 1, h, on);
    }

    /** Text in 5x7 characters, @p scale times enlarged; returns the width */
    int text(int x, int y, const char *s, int scale = 1, bool on = true)
    {
        int x0 = x;
        for (; *s; s++) {
            int c = toupper(static_cast<unsigned char>(*s));
            if (c < 0x20 || c > 0x5F) {
                c = '?';
            }
            const uint8_t *g = kFont[c - 0x20];
            for (int col = 0; col < 5; col++) {
                for (int row = 0; row < 7; row++) {
                    if (g[col] & (1u << row)) {
                        fill(x + col * scale, y + row * scale, scale, scale, on);
                    }
                }
            }
            x += 6 * scale;
        }
        return x - x0;
    }

    static int text_width(const char *s, int scale = 1)
    {
        return int(strlen(s)) * 6 * scale;
    }
};

Canvas canvas;
uint8_t sent[display::kFrameBytes];
bool sent_valid = false;

void send()
{
    if (sent_valid && memcmp(sent, canvas.fb, sizeof(sent)) == 0) {
        return;
    }
    memcpy(sent, canvas.fb, sizeof(sent));
    sent_valid = true;
    display::show(sent);
}

/* --- startup animation ------------------------------------------------------ */

constexpr unsigned kAnimFrames = 40;
constexpr uint32_t kAnimFrameMs = 40;

void draw_intro(unsigned f)
{
    Canvas &c = canvas;
    c.clear();

    /* eight little faders, sliding in a wave that settles in the middle */
    constexpr int kTop = 30, kBottom = 62, kMid = (kTop + kBottom) / 2;
    int amp = f < 26 ? 13 : 13 * int(kAnimFrames - f) / int(kAnimFrames - 26);
    for (int i = 0; i < 8; i++) {
        int x = 8 + i * 16;
        c.fill(x, kTop, 1, kBottom - kTop);
        int y = kMid + amp * kSin[(f * 2 + i * 4) % 32] / 127;
        c.fill(x - 4, y - 2, 9, 5);
        c.fill(x - 3, y, 7, 1, false);          /* the knob's grip line */
    }

    /* the name drops in letter by letter */
    static const char kName[] = "MIXEER";
    constexpr int kScale = 3;
    int x = (kWidth - Canvas::text_width(kName, kScale)) / 2 + kScale / 2;
    for (int i = 0; kName[i]; i++) {
        int start = 4 + i * 3;
        if (int(f) >= start) {
            int y = 2 - 3 * (start + 4 - int(f) > 0 ? start + 4 - int(f) : 0);
            char s[2] = { kName[i], '\0' };
            c.text(x + i * 6 * kScale, y, s, kScale);
        }
    }
    send();
}

/* --- channel screen ---------------------------------------------------------- */

constexpr int kTrackTop = 12;
constexpr int kTrackBottom = 53;
constexpr int kLabelY = 56;

/** y of a value 0..kPosMax on the track */
int value_y(uint16_t v, int knob_h)
{
    int span = kTrackBottom - kTrackTop - knob_h;
    return kTrackBottom - knob_h - span * v / kPosMax;
}

void draw_channel(int cx, unsigned ch, const ChannelStatus &s, unsigned frame)
{
    Canvas &c = canvas;

    char label[2] = { char('0' + ch), '\0' };
    if (s.mute) {
        c.fill(cx - 4, kLabelY - 1, 9, 9);
        c.text(cx - 2, kLabelY, label, 1, false);
    }
    else {
        c.text(cx - 2, kLabelY, label);
    }

    if (s.encoder) {
        /* level bar */
        int y = value_y(s.pos, 0);
        c.rect(cx - 4, kTrackTop, 9, kTrackBottom - kTrackTop);
        if (s.mute) {
            c.fill(cx - 4, y, 9, 1);
        }
        else {
            c.fill(cx - 4, y, 9, kTrackBottom - y);
        }
        return;
    }

    if (s.mode == Mode::Calibrate) {
        c.fill(cx, kTrackTop, 1, kTrackBottom - kTrackTop);
        return;                             /* the HANDS OFF box covers it */
    }
    if (!s.cal.usable()) {
        const char *mark = s.cal.state == CalState::Absent ? "-" :
                           s.cal.state == CalState::Failed ? "!" : "?";
        c.text(cx - 2, (kTrackTop + kTrackBottom) / 2 - 3, mark);
        return;
    }

    /* fader: track, knob at the position, target tick while seeking */
    c.fill(cx, kTrackTop, 1, kTrackBottom - kTrackTop);
    constexpr int kKnobH = 5;
    int y = value_y(s.pos, kKnobH);
    c.fill(cx - 4, y, 9, kKnobH, false);
    if (s.mute) {
        c.rect(cx - 4, y, 9, kKnobH);
    }
    else {
        c.fill(cx - 4, y, 9, kKnobH);
        c.fill(cx - 3, y + kKnobH / 2, 7, 1, false);
    }
    if (s.mode == Mode::Seek) {
        int ty = value_y(s.target, kKnobH) + kKnobH / 2;
        c.fill(cx + 6, ty, 2, 1);
    }
    if (s.mode == Mode::Manual && (frame / 4) % 2) {
        c.fill(cx - 6, y + kKnobH / 2, 1, 1);    /* hand on the knob */
        c.fill(cx + 6, y + kKnobH / 2, 1, 1);
    }
}

void draw_channels(unsigned frame)
{
    Canvas &c = canvas;
    c.clear();

    c.text(0, 0, "MIXEER");
    if (protocol::connected()) {
        c.text(kWidth - Canvas::text_width("USB"), 0, "USB");
    }
    c.fill(0, 9, kWidth, 1);

    int cw = kWidth / kNumChannels;
    cw = cw > 24 ? 24 : cw;
    int x0 = (int(kWidth) - cw * int(kNumChannels)) / 2;
    bool calibrating = channels::auto_cal_pending();
    for (unsigned ch = 0; ch < kNumChannels; ch++) {
        ChannelStatus s = channels::status(ch);
        calibrating |= !s.encoder && s.mode == Mode::Calibrate;
        draw_channel(x0 + int(ch) * cw + cw / 2, ch, s, frame);
    }

    if (calibrating) {
        c.fill(14, 20, 100, 26, false);
        c.rect(14, 20, 100, 26);
        if ((frame / 5) % 2 == 0) {
            c.text((kWidth - Canvas::text_width("HANDS OFF")) / 2, 24, "HANDS OFF");
        }
        c.text((kWidth - Canvas::text_width("CALIBRATING")) / 2, 35, "CALIBRATING");
    }
    send();
}

constexpr uint32_t kFrameMs = 50;

char stack[THREAD_STACKSIZE_DEFAULT];

void sleep_until(uint32_t t)
{
    int32_t left = int32_t(t - ztimer_now(ZTIMER_MSEC));
    if (left > 0) {
        ztimer_sleep(ZTIMER_MSEC, left);
    }
}

void *ui_thread(void *)
{
    uint32_t next = ztimer_now(ZTIMER_MSEC);
    for (unsigned f = 0; f < kAnimFrames; f++) {
        draw_intro(f);
        next += kAnimFrameMs;
        sleep_until(next);
    }
    for (unsigned f = 0;; f++) {
        draw_channels(f);
        next += kFrameMs;
        uint32_t now = ztimer_now(ZTIMER_MSEC);
        if (int32_t(next - now) < 0) {
            next = now;                 /* slow bus: don't try to catch up */
        }
        sleep_until(next);
    }
    return nullptr;
}

} // namespace

int start()
{
    int res = display::init();
    if (res != 0) {
        return res;
    }
    thread_create(stack, sizeof(stack), THREAD_PRIORITY_MAIN + 1, 0, ui_thread,
                  nullptr, "ui");
    return 0;
}

} // namespace mixeer::ui
