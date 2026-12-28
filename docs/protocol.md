# Mixeer host protocol, version 1

How a companion app talks to Mixeer: it reads the channels (faders and
encoders), sets their values and mute states, and is told when a user moves,
turns or presses something.

The protocol has two layers:

| Layer | What | Where |
|---|---|---|
| message | one [CBOR](https://www.rfc-editor.org/rfc/rfc8949) array per message | every transport |
| framing | COBS + CRC-16, `0x00` delimited | byte streams only: USB serial (now), TCP (later) |

Transports that carry packets (BLE characteristics, UDP/CoAP) send the
messages as they are, without the framing.

## Transport: USB serial

Mixeer uses the board's USB serial port: the USB-UART bridge of the
ESP32-DevKitC (CP2102), the ESP32-S3's USB port, or the nRF52840 DK's J-Link
port. Settings: 115200 baud, 8N1, no flow control.

The **shell shares the port**: what the device sends outside frames is text
(boot messages, shell output), and text lines the host sends go to the shell.
A companion app ignores all bytes outside frames.

The DTR line depends on the kind of port:

- **USB-UART bridge** (CP2102, CH340, FTDI; ESP32 DevKits): DTR and RTS
  drive the board's reset and boot pins. Open the port with both
  deasserted. Opening can still reset the board: retry `HELLO` until `INFO`
  arrives (up to ~5 s while it boots).
- **Native USB** (RIOT's CDC ACM: ESP32-S3 USB port, nRF52840, SAMD21 XIAO):
  the device sends only while the host asserts DTR, as terminals do. The
  board doesn't reset.

## Framing

```
0x00 | COBS( message | CRC-16 ) | 0x00
```

- `message`: the CBOR encoded message, at most 256 bytes.
- `CRC-16`: CRC-16/CCITT-FALSE (polynomial 0x1021, initial value 0xFFFF, no
  reflection, no final XOR) over `message`, appended big-endian. Python:
  `binascii.crc_hqx(message, 0xFFFF)`.
- [COBS](https://en.wikipedia.org/wiki/Consistent_Overhead_Byte_Stuffing)
  removes every `0x00`, so `0x00` only ever delimits frames.

The leading `0x00` ends whatever came before (text, a broken frame). A
receiver drops frames that fail COBS decoding or the CRC, or are too long,
and resynchronizes at the next `0x00`.

## Messages

Every message is a CBOR array whose first element is the message type:

```
[type, field1, field2, ...]
```

Rules that keep versions compatible:

- New fields are only ever appended. A receiver ignores fields it doesn't
  know at the end of a message.
- A device answers a request type it doesn't know with `ACK` and result
  `3`; a host ignores notification types it doesn't know.
- A change that breaks these rules increases the protocol version.

Types: requests 1–31 (host → device), replies 32–63 and notifications 64–95
(device → host).

### Requests

Every request carries an `id` (0–65535) that the host picks; the reply
carries the same `id`.

| Type | Message | Reply |
|---|---|---|
| 1 | `[1, id, version]` HELLO: start a session, `version` = highest protocol version the host speaks | `INFO` |
| 2 | `[2, id]` GET_STATE | `STATE` |
| 3 | `[3, id, ch, value]` SET_VALUE: move fader `ch` to `value` / set encoder `ch` to `value` | `ACK` |
| 4 | `[4, id, ch, muted]` SET_MUTE (`muted`: bool) | `ACK` |
| 5 | `[5, id, ch]` CALIBRATE fader `ch`, or all fader slots if `ch` is `null` (faders move!) | `ACK`, results as `CHANNEL` notifications |
| 6 | `[6, id]` FORGET_CALIBRATION: erase the stored calibration | `ACK` |

### Replies

| Type | Message |
|---|---|
| 32 | `[32, id, version, board, kinds, max_value]` INFO |
| 33 | `[33, id, channels]` STATE |
| 34 | `[34, id, result]` ACK |

- `version`: protocol version the device uses for this session (1).
- `board`: text, the firmware's RIOT board name, e.g. `"esp32-wroom-32"`.
- `kinds`: one entry per channel slot: `0` fader, `1` encoder. Its length
  is the number of slots.
- `max_value`: values run from 0 to this (1023).
- `channels`: one entry per channel slot, `[value, muted, status]`:
  - `value`: fader position / encoder value
  - `muted`: bool
  - `status`: `0` fader not calibrated yet, `1` in use, `2` fader slot with
    nothing connected, `3` fader calibration failed. Encoders are always `1`.

ACK `result`:

| Result | Meaning |
|---|---|
| 0 | done |
| 1 | bad request: malformed, wrong channel number, value out of range |
| 2 | the channel isn't in use (fader slot with status other than `1`), or calibrating an encoder |
| 3 | unknown request type |
| 4 | device error (e.g. the calibration could not be erased) |

### Notifications

Sent after the first `HELLO`, without a request:

| Type | Message | When |
|---|---|---|
| 64 | `[64, ch, value]` VALUE | a fader was moved by hand (at most every 10 ms while it moves, and once more when it is released), an encoder turned, or a fader stopped short of its target (then with the position it reached) |
| 65 | `[65, ch, muted]` MUTE | the mute state changed: encoder button, shell, or a `SET_MUTE` |
| 66 | `[66, ch, status]` CHANNEL | a fader's `status` changed (calibration finished) |
| 67 | `[67, active]` FAULT | the motor driver reports a fault, all motors off; `active` is `true` (`false`, fault cleared, is reserved) |

`SET_VALUE` itself produces no `VALUE` notification: the host knows the value
it set.

## Session

```
host                                device
 |  [1, 1, 1]            HELLO        |
 |----------------------------------->|
 |  [32, 1, 1, "esp32-wroom-32",      |
 |   [0, 0, 0, 0, 1, 1], 1023] INFO   |
 |<-----------------------------------|
 |  [2, 2]               GET_STATE    |
 |----------------------------------->|
 |  [33, 2, [[512, false, 1], ...]]   |
 |<-----------------------------------|
 |  [3, 3, 0, 800]       SET_VALUE    |
 |----------------------------------->|
 |  [34, 3, 0]           ACK          |
 |<-----------------------------------|
 |               ... user turns encoder 4
 |  [64, 4, 336]         VALUE        |
 |<-----------------------------------|
```

On a console shared with the shell, `HELLO` makes the device quiet: no
prompt, no echo, and no text event lines (events go to the app instead).
Typing a text line brings prompt and echo back for a human at a terminal;
event lines stay off while an app is connected, except with `watch on`.
The session lasts until the device resets.

## Mapping to the device model

The [SDF model](../model/mixeer.sdf.json) describes the same affordances:

| SDF | Protocol |
|---|---|
| `slotCount`, `channel/kind`, `board` | `INFO` |
| `channel/position`, `mute`, `calibration/state` | `STATE` |
| `channel/target` (write) | `SET_VALUE` |
| `channel/mute` (write) | `SET_MUTE` |
| `channel/calibrate`, `calibrateAll` | `CALIBRATE` |
| `forgetCalibration` | `FORGET_CALIBRATION` |
| `channel/moved`, `seekTimeout` | `VALUE` |
| `channel/muteChanged` | `MUTE` |
| `calibrationDone`, `calibrationFailed`, `notConnected` | `CHANNEL` |
| `motorFault` | `FAULT` |
