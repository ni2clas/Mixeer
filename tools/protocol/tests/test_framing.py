import os
import random

from mixeer.framing import FrameReader, cobs_decode, cobs_encode, crc16, encode_frame


def test_crc16_check_value():
    assert crc16(b"123456789") == 0x29B1      # CRC-16/CCITT-FALSE check value


def test_cobs_round_trip():
    rnd = random.Random(1)
    cases = [b"", b"\0", b"\0\0", b"\x11\0\x22", bytes(range(1, 255)),
             bytes(range(1, 256)), bytes(300)]
    cases += [bytes(rnd.randrange(3) and rnd.randrange(256) for _ in range(rnd.randrange(600)))
              for _ in range(200)]
    for data in cases:
        enc = cobs_encode(data)
        assert 0 not in enc
        assert cobs_decode(enc) == data


def test_reader_splits_text_and_frames():
    r = FrameReader()
    stream = b"boot\r\n> " + encode_frame(b"\x82\x01\x02") + b"shell\n" + encode_frame(b"\x80")
    msgs = []
    for i in range(0, len(stream), 3):          # arrives in pieces
        msgs += r.feed(stream[i:i + 3])
    assert msgs == [b"\x82\x01\x02", b"\x80"]
    assert r.lines == ["boot", "> shell"]


def test_reader_drops_broken_frames():
    r = FrameReader()
    good = encode_frame(b"\x81\x05")
    bad = bytearray(good)
    bad[2] ^= 0x40
    assert r.feed(bytes(bad) + good) == [b"\x81\x05"]
    assert r.dropped == 1


def test_reader_drops_overlong_frames():
    r = FrameReader()
    long = b"\0" + cobs_encode(os.urandom(400)) + b"\0"
    assert r.feed(long + encode_frame(b"\x80")) == [b"\x80"]
