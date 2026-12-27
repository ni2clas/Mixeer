"""Host side of the Mixeer protocol (docs/protocol.md), for testing the firmware."""

from .client import (Client, ProtocolError, Info, Channel, KIND_FADER,
                     KIND_ENCODER, STATUS_NAMES)
from .framing import FrameReader, encode_frame

__all__ = ["Client", "ProtocolError", "Info", "Channel", "KIND_FADER",
           "KIND_ENCODER", "STATUS_NAMES", "FrameReader", "encode_frame"]
