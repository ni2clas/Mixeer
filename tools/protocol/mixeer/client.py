"""Mixeer protocol client (docs/protocol.md).

    with Client.serial("/dev/ttyUSB0") as m:     # or Client.process([...])
        info = m.hello()
        for ch in m.state(): ...
        m.set_value(0, 512)
        for note in m.notifications(timeout=10): ...
"""

import dataclasses
import itertools
import os
import queue
import signal
import subprocess
import threading
import time

import cbor2

from .framing import FrameReader, encode_frame

PROTOCOL_VERSION = 1

# message types
HELLO, GET_STATE, SET_VALUE, SET_MUTE, CALIBRATE, FORGET_CALIBRATION = range(1, 7)
INFO, STATE, ACK = 32, 33, 34
VALUE, MUTE, CHANNEL, FAULT = 64, 65, 66, 67

KIND_FADER, KIND_ENCODER = 0, 1
STATUS_NAMES = {0: "not calibrated", 1: "in use", 2: "not connected", 3: "failed"}
RESULT_NAMES = {0: "ok", 1: "bad request", 2: "channel not in use",
                3: "unknown request", 4: "device error"}


class ProtocolError(Exception):
    pass


@dataclasses.dataclass
class Info:
    version: int
    board: str
    kinds: list
    max_value: int


@dataclasses.dataclass
class Channel:
    value: int
    muted: bool
    status: int


@dataclasses.dataclass
class Notification:
    type: int
    args: list

    @property
    def name(self):
        return {VALUE: "value", MUTE: "mute", CHANNEL: "channel",
                FAULT: "fault"}.get(self.type, str(self.type))


# USB-UART bridges whose DTR/RTS lines drive a board's reset and boot pins
# (ESP32 DevKits): CP210x, CH34x, FTDI
_UART_BRIDGE_VIDS = {0x10C4, 0x1A86, 0x0403}


def _is_uart_bridge(port):
    from serial.tools import list_ports
    for p in list_ports.comports():
        if p.device == port or os.path.realpath(port) == p.device:
            return p.vid in _UART_BRIDGE_VIDS
    return False


class _SerialTransport:
    def __init__(self, port, baudrate=115200, dtr=None):
        import serial
        self._s = serial.Serial()
        self._s.port, self._s.baudrate, self._s.timeout = port, baudrate, 0.05
        if dtr is None:
            # A USB-UART bridge: asserted DTR/RTS would hold an ESP32 DevKit
            # in reset or boot mode. Native USB (RIOT's CDC ACM, e.g. the
            # XIAO SAMD21): the device only sends while DTR is asserted.
            dtr = not _is_uart_bridge(port)
        self._s.dtr = dtr
        self._s.rts = False
        self._s.open()

    def read(self):
        return self._s.read(4096)

    def write(self, data):
        self._s.write(data)
        self._s.flush()

    def close(self):
        self._s.close()


class _ProcessTransport:
    """The native64 simulator, talking over its stdin / stdout."""

    def __init__(self, argv):
        # own process group: RIOT native starts a second process, which a
        # kill of the first one alone leaves running
        self._p = subprocess.Popen(argv, stdin=subprocess.PIPE,
                                   stdout=subprocess.PIPE, bufsize=0,
                                   start_new_session=True)

    def read(self):
        data = os.read(self._p.stdout.fileno(), 4096)
        if not data:
            raise EOFError("simulator exited")
        return data

    def write(self, data):
        self._p.stdin.write(data)
        self._p.stdin.flush()

    def close(self):
        try:
            os.killpg(self._p.pid, signal.SIGKILL)  # native ignores SIGTERM
        except ProcessLookupError:
            pass
        self._p.wait()


class Client:
    def __init__(self, transport):
        self._t = transport
        self._reader = FrameReader()
        self._ids = itertools.count(1)
        self._replies = {}
        self._cond = threading.Condition()
        self._notes = queue.Queue()
        self._running = True
        self._thread = threading.Thread(target=self._rx, daemon=True)
        self._thread.start()

    @classmethod
    def serial(cls, port, baudrate=115200, dtr=None):
        """`dtr`: None decides by the USB IDs (off for UART bridges)."""
        return cls(_SerialTransport(port, baudrate, dtr))

    @classmethod
    def process(cls, argv):
        return cls(_ProcessTransport(argv))

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        self.close()

    def close(self):
        self._running = False
        self._t.close()

    # --- receiving ---------------------------------------------------------------

    def _rx(self):
        while self._running:
            try:
                data = self._t.read()
            except Exception:       # transport closed
                return
            if not data:
                continue
            for raw in self._reader.feed(data):
                self._dispatch(raw)

    def _dispatch(self, raw):
        try:
            msg = cbor2.loads(raw)
        except Exception:
            return
        if not isinstance(msg, list) or not msg or not isinstance(msg[0], int):
            return
        mtype = msg[0]
        if 32 <= mtype <= 63 and len(msg) >= 2:
            with self._cond:
                self._replies[msg[1]] = msg
                self._cond.notify_all()
        elif 64 <= mtype <= 95:
            self._notes.put(Notification(mtype, msg[1:]))

    @property
    def text_lines(self):
        """Text the device printed outside frames (shell, boot log)."""
        return self._reader.lines

    # --- requests ------------------------------------------------------------------

    def _send(self, mtype, *args):
        rid = next(self._ids) & 0xFFFF
        self._t.write(encode_frame(cbor2.dumps([mtype, rid, *args])))
        return rid

    def _wait(self, rid, timeout):
        deadline = time.monotonic() + timeout
        with self._cond:
            while rid not in self._replies:
                left = deadline - time.monotonic()
                if left <= 0:
                    return None
                self._cond.wait(left)
            return self._replies.pop(rid)

    def request(self, mtype, *args, timeout=2.0):
        reply = self._wait(self._send(mtype, *args), timeout)
        if reply is None:
            raise ProtocolError(f"no reply to request type {mtype}")
        return reply

    def _ack(self, mtype, *args):
        reply = self.request(mtype, *args)
        if reply[0] != ACK:
            raise ProtocolError(f"unexpected reply {reply}")
        if reply[2] != 0:
            raise ProtocolError(RESULT_NAMES.get(reply[2], f"result {reply[2]}"))

    def hello(self, timeout=6.0):
        """Start the session; retries while the device boots."""
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            reply = self._wait(self._send(HELLO, PROTOCOL_VERSION), 0.5)
            if reply and reply[0] == INFO:
                _, _, version, board, kinds, max_value, *_ = reply
                return Info(version, board, list(kinds), max_value)
        raise ProtocolError("device does not answer HELLO")

    def state(self):
        reply = self.request(GET_STATE)
        if reply[0] != STATE:
            raise ProtocolError(f"unexpected reply {reply}")
        return [Channel(v, m, s) for v, m, s, *_ in reply[2]]

    def set_value(self, ch, value):
        self._ack(SET_VALUE, ch, value)

    def set_mute(self, ch, muted):
        self._ack(SET_MUTE, ch, bool(muted))

    def calibrate(self, ch=None):
        """Calibrate fader `ch`, or all fader slots (faders move!)."""
        self._ack(CALIBRATE, ch)

    def forget_calibration(self):
        self._ack(FORGET_CALIBRATION)

    def send_text(self, line):
        """A line for the device's shell (e.g. `sim turn 6 3` in the simulator)."""
        self._t.write(line.encode() + b"\n")

    # --- notifications --------------------------------------------------------------

    def next_notification(self, timeout=None):
        try:
            return self._notes.get(timeout=timeout)
        except queue.Empty:
            return None

    def notifications(self, timeout=None):
        """Yield notifications until none arrives for `timeout` seconds."""
        while (n := self.next_notification(timeout)) is not None:
            yield n
