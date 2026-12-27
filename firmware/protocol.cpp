/*
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief   Host protocol, see docs/protocol.md
 *
 * Every message is a CBOR array [type, ...]. Requests are answered from the
 * link's receive thread; notifications are sent from the thread that
 * forwards channel events.
 */

#include <cstdio>

#include "nanocbor/nanocbor.h"

#include "mixeer/channel_control.hpp"
#include "mixeer/config.hpp"
#include "mixeer/link.hpp"
#include "mixeer/protocol.hpp"

namespace mixeer::protocol {

namespace {

/* message types */
enum : uint32_t {
    kHello = 1,
    kGetState = 2,
    kSetValue = 3,
    kSetMute = 4,
    kCalibrate = 5,
    kForgetCalibration = 6,

    kInfo = 32,
    kState = 33,
    kAck = 34,

    kValue = 64,
    kMute = 65,
    kChannel = 66,
    kFault = 67,
};

/* ACK results */
enum : uint32_t {
    kOk = 0,
    kBadRequest = 1,
    kNotInUse = 2,
    kUnknownRequest = 3,
    kDeviceError = 4,
};

volatile bool session = false;

/** Encodes one message into a buffer and sends it */
struct Message {
    uint8_t buf[link::kMaxMessage];
    nanocbor_encoder_t enc;

    explicit Message(size_t fields)
    {
        nanocbor_encoder_init(&enc, buf, sizeof(buf));
        nanocbor_fmt_array(&enc, fields);
    }

    void send()
    {
        size_t len = nanocbor_encoded_len(&enc);
        if (len <= sizeof(buf)) {
            link::send(buf, len);
        }
    }
};

/** Channel status as in STATE / CHANNEL */
uint32_t status_code(const ChannelStatus &s)
{
    switch (s.cal.state) {
    case CalState::None:   return 0;
    case CalState::Ok:     return 1;
    case CalState::Absent: return 2;
    case CalState::Failed: return 3;
    }
    return 0;
}

void send_ack(uint32_t id, uint32_t result)
{
    Message m(3);
    nanocbor_fmt_uint(&m.enc, kAck);
    nanocbor_fmt_uint(&m.enc, id);
    nanocbor_fmt_uint(&m.enc, result);
    m.send();
}

void send_info(uint32_t id)
{
    Message m(6);
    nanocbor_fmt_uint(&m.enc, kInfo);
    nanocbor_fmt_uint(&m.enc, id);
    nanocbor_fmt_uint(&m.enc, kVersion);
    nanocbor_put_tstr(&m.enc, RIOT_BOARD);
    nanocbor_fmt_array(&m.enc, kNumChannels);
    for (unsigned ch = 0; ch < kNumChannels; ch++) {
        nanocbor_fmt_uint(&m.enc, is_encoder(ch) ? 1 : 0);
    }
    nanocbor_fmt_uint(&m.enc, kPosMax);
    m.send();
}

void send_state(uint32_t id)
{
    Message m(3);
    nanocbor_fmt_uint(&m.enc, kState);
    nanocbor_fmt_uint(&m.enc, id);
    nanocbor_fmt_array(&m.enc, kNumChannels);
    for (unsigned ch = 0; ch < kNumChannels; ch++) {
        ChannelStatus s = channels::status(ch);
        nanocbor_fmt_array(&m.enc, 3);
        nanocbor_fmt_uint(&m.enc, s.pos);
        nanocbor_fmt_bool(&m.enc, s.mute);
        nanocbor_fmt_uint(&m.enc, status_code(s));
    }
    m.send();
}

/** Reads a channel number; false if missing or out of range */
bool get_channel(nanocbor_value_t &arr, unsigned &ch)
{
    uint32_t v;
    if (nanocbor_get_uint32(&arr, &v) < 0 || v >= kNumChannels) {
        return false;
    }
    ch = v;
    return true;
}

/** Handles one request (after type and id); returns the ACK result, or -1
 *  if the reply was already sent */
int handle(uint32_t type, uint32_t id, nanocbor_value_t &arr)
{
    unsigned ch;
    switch (type) {
    case kHello: {
        uint32_t version;
        if (nanocbor_get_uint32(&arr, &version) < 0 || version < 1) {
            return kBadRequest;
        }
        session = true;
        link::set_quiet(true);
        send_info(id);
        return -1;
    }
    case kGetState:
        send_state(id);
        return -1;

    case kSetValue: {
        uint32_t value;
        if (!get_channel(arr, ch) || nanocbor_get_uint32(&arr, &value) < 0 ||
            value > kPosMax) {
            return kBadRequest;
        }
        return channels::set_target(ch, value) ? kOk : kNotInUse;
    }
    case kSetMute: {
        bool muted;
        if (!get_channel(arr, ch) || nanocbor_get_bool(&arr, &muted) < 0) {
            return kBadRequest;
        }
        channels::set_mute(ch, muted);
        return kOk;
    }
    case kCalibrate:
        if (nanocbor_get_null(&arr) >= 0) {
            channels::calibrate_all();
            return kOk;
        }
        if (!get_channel(arr, ch)) {
            return kBadRequest;
        }
        if (!is_fader(ch)) {
            return kNotInUse;
        }
        channels::calibrate(ch);
        return kOk;

    case kForgetCalibration:
        channels::forget();
        return kOk;
    }
    return kUnknownRequest;
}

void on_message(const uint8_t *msg, size_t len)
{
    nanocbor_value_t dec, arr;
    nanocbor_decoder_init(&dec, msg, len);
    uint32_t type, id;
    if (nanocbor_enter_array(&dec, &arr) < 0 ||
        nanocbor_get_uint32(&arr, &type) < 0) {
        return;                 /* not even a request: nobody to answer */
    }
    if (type < 1 || type > 31) {
        return;                 /* not a request type */
    }
    if (nanocbor_get_uint32(&arr, &id) < 0 || id > 0xffff) {
        return;
    }
    int result = handle(type, id, arr);
    if (result >= 0) {
        send_ack(id, result);
    }
}

void send_pair(uint32_t type, unsigned ch, bool is_bool, uint32_t value)
{
    Message m(3);
    nanocbor_fmt_uint(&m.enc, type);
    nanocbor_fmt_uint(&m.enc, ch);
    if (is_bool) {
        nanocbor_fmt_bool(&m.enc, value != 0);
    }
    else {
        nanocbor_fmt_uint(&m.enc, value);
    }
    m.send();
}

} // namespace

int start()
{
    return link::start(on_message);
}

bool connected()
{
    return session;
}

void notify(const Event &ev)
{
    if (!session) {
        return;
    }
    switch (ev.type) {
    case EventType::Moved:
    case EventType::SeekTimeout:
        send_pair(kValue, ev.ch, false, ev.value);
        break;
    case EventType::MuteChanged:
        send_pair(kMute, ev.ch, true, ev.value);
        break;
    case EventType::CalDone:
        send_pair(kChannel, ev.ch, false, 1);
        break;
    case EventType::CalAbsent:
        send_pair(kChannel, ev.ch, false, 2);
        break;
    case EventType::CalFailed:
        send_pair(kChannel, ev.ch, false, 3);
        break;
    case EventType::DriverFault: {
        Message m(2);
        nanocbor_fmt_uint(&m.enc, kFault);
        nanocbor_fmt_bool(&m.enc, true);
        m.send();
        break;
    }
    default:
        break;
    }
}

} // namespace mixeer::protocol
