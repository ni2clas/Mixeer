"""End to end against the native64 simulator (make -C firmware BOARD=native64).

The default simulator layout: fader slots 0..5 (4 and 5 empty), encoders 6, 7.
"""

import os
import time

import pytest

from mixeer import Client, KIND_ENCODER, KIND_FADER, ProtocolError

ELF = os.path.join(os.path.dirname(__file__), "..", "..", "..", "firmware", "bin", "native64",
                   "mixeer.elf")

pytestmark = pytest.mark.skipif(not os.path.exists(ELF), reason="native64 build missing")


@pytest.fixture(scope="module")
def dev():
    m = Client.process([ELF])
    if m.hello().kinds != [KIND_FADER] * 6 + [KIND_ENCODER] * 2:
        m.close()
        pytest.fail("the native64 build doesn't have the default layout (scripts/ci-build.sh "
                    "leaves its last variant behind): make -C firmware BOARD=native64 clean all")
    # first boot: the simulator calibrates; wait until all fader slots report
    seen = set()
    deadline = time.monotonic() + 20
    while len(seen) < 6 and time.monotonic() < deadline:
        n = m.next_notification(timeout=1)
        if n and n.name == "channel":
            seen.add(n.args[0])
    yield m
    m.close()


def drain(m, timeout=0.3):
    return list(m.notifications(timeout=timeout))


def test_info(dev):
    info = dev.hello()
    assert info.version == 1
    assert info.board == "native64"
    assert info.kinds == [KIND_FADER] * 6 + [KIND_ENCODER] * 2
    assert info.max_value == 1023


def test_state_after_calibration(dev):
    st = dev.state()
    assert [c.status for c in st] == [1, 1, 1, 1, 2, 2, 1, 1]
    assert not any(c.muted for c in st)


def test_set_fader(dev):
    drain(dev)
    dev.set_value(0, 700)
    time.sleep(1.5)
    assert abs(dev.state()[0].value - 700) <= 10


def test_set_refused(dev):
    with pytest.raises(ProtocolError, match="not in use"):
        dev.set_value(4, 100)           # nothing connected
    with pytest.raises(ProtocolError, match="bad request"):
        dev.set_value(9, 100)
    with pytest.raises(ProtocolError, match="bad request"):
        dev.set_value(0, 5000)
    with pytest.raises(ProtocolError, match="not in use"):
        dev.calibrate(6)                # encoder


def test_unknown_request(dev):
    reply = dev.request(31)
    assert reply == [34, reply[1], 3]


def test_encoder_turn_and_press(dev):
    dev.set_value(6, 100)
    drain(dev)
    dev.send_text("sim turn 6 2")
    notes = drain(dev, 1.0)
    values = [n.args for n in notes if n.name == "value"]
    assert values and values[-1][0] == 6 and values[-1][1] > 100

    dev.send_text("sim press 7")
    notes = drain(dev, 1.0)
    assert [7, True] in [n.args for n in notes if n.name == "mute"]
    assert dev.state()[7].muted


def test_set_mute(dev):
    dev.set_mute(2, True)
    assert dev.state()[2].muted
    dev.set_mute(2, False)
    assert not dev.state()[2].muted


def test_shell_still_works_and_is_quiet(dev):
    dev.text_lines.clear()
    dev.send_text("mute 3")
    time.sleep(0.5)
    out = "\n".join(dev.text_lines)
    assert "3" in out
    dev.hello()                         # back to quiet after typing
