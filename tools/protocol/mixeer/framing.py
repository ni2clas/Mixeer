"""Byte stream framing: 0x00 | COBS(message | CRC-16/CCITT-FALSE) | 0x00.

Text between frames (shell output, boot log) is collected separately.
"""

import binascii

MAX_MESSAGE = 256


def crc16(data: bytes) -> int:
    """CRC-16/CCITT-FALSE: poly 0x1021, init 0xFFFF."""
    return binascii.crc_hqx(data, 0xFFFF)


def cobs_encode(data: bytes) -> bytes:
    out = bytearray([0])
    code_pos, code = 0, 1
    for b in data:
        if b == 0:
            out[code_pos] = code
            code_pos, code = len(out), 1
            out.append(0)
            continue
        out.append(b)
        code += 1
        if code == 0xFF:
            out[code_pos] = code
            code_pos, code = len(out), 1
            out.append(0)
    out[code_pos] = code
    return bytes(out)


def cobs_decode(data: bytes) -> bytes:
    out = bytearray()
    i = 0
    while i < len(data):
        code = data[i]
        i += 1
        if code == 0 or i + code - 1 > len(data):
            raise ValueError("malformed COBS")
        out += data[i:i + code - 1]
        i += code - 1
        if code != 0xFF and i < len(data):
            out.append(0)
    return bytes(out)


def encode_frame(message: bytes) -> bytes:
    if len(message) > MAX_MESSAGE:
        raise ValueError("message too long")
    crc = crc16(message)
    return b"\0" + cobs_encode(message + bytes([crc >> 8, crc & 0xFF])) + b"\0"


class FrameReader:
    """Splits a byte stream into messages and text.

    feed() returns the intact messages found; text lines end up in `lines`,
    dropped (broken) frames are counted in `dropped`.
    """

    def __init__(self):
        self._in_frame = False
        self._frame = bytearray()
        self._text = bytearray()
        self.lines = []
        self.dropped = 0

    def feed(self, data: bytes) -> list:
        messages = []
        for b in data:
            if not self._in_frame:
                if b == 0:
                    self._in_frame = True
                    self._frame.clear()
                elif b == 0x0A:
                    self.lines.append(self._text.decode(errors="replace").rstrip("\r"))
                    self._text.clear()
                else:
                    self._text.append(b)
                continue
            if b != 0:
                self._frame.append(b)
                continue
            if not self._frame:
                continue            # 0x00 0x00: still waiting for the frame
            self._in_frame = False
            msg = self._decode(bytes(self._frame))
            if msg is None:
                self.dropped += 1
            else:
                messages.append(msg)
        return messages

    @staticmethod
    def _decode(frame: bytes):
        try:
            payload = cobs_decode(frame)
        except ValueError:
            return None
        if len(payload) < 3 or len(payload) > MAX_MESSAGE + 2:
            return None
        msg, crc = payload[:-2], payload[-2] << 8 | payload[-1]
        return msg if crc16(msg) == crc else None
