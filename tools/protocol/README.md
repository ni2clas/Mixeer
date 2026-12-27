# Protocol test tool

A minimal Python implementation of the host side of the Mixeer protocol
([docs/protocol.md](../../docs/protocol.md)), **for testing the firmware
only**. The companion app is a separate project in its own repository and
follows the protocol document, not this code.

It needs `pyserial` and `cbor2`, both in the repository's `nix-shell`.

| Path | |
|---|---|
| `mixeer/framing.py` | COBS + CRC-16 framing, splits frames from shell text |
| `mixeer/client.py` | requests, replies, notifications; over a serial port or the native64 simulator |
| `mixeerctl` | exercise a device by hand |
| `tests/` | `pytest`: framing unit tests, end-to-end tests against the simulator (also run in CI) |

```sh
make -C firmware BOARD=native64 all      # the default simulator layout
cd tools/protocol && pytest

tools/protocol/mixeerctl info            # a device on /dev/ttyUSB0
tools/protocol/mixeerctl --port /dev/ttyACM0 monitor
```

Opening the serial port of an ESP32 DevKit can reset the board; the tool
retries `HELLO` for up to 6 s while it boots.
