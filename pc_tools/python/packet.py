"""Canonical 49-byte ADS1299-Core host packet codec, status-word decoder,
multi-device flags helper, and stateful byte-stream resynchronizer.
"""

from __future__ import annotations

from dataclasses import dataclass
import struct

SYNC = b"\xA5\x5A"
SUPPORTED_VERSION = 0x00
PACKET_LEN = 49
BODY_LEN_WITHOUT_CRC = 45
FULL_SCALE_COUNTS = float(1 << 23)

FLAG_DEV_INDEX_MASK = 0x07
FLAG_DEV_COUNT_MASK = 0x38
FLAG_DEV_COUNT_SHIFT = 3
FLAG_OVERFLOW = 0x40
FLAG_ALERT = 0x80


def crc16_ccitt(data: bytes, init: int = 0xFFFF) -> int:
    crc = init & 0xFFFF
    for byte in data:
        crc ^= byte << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if (crc & 0x8000) else (crc << 1) & 0xFFFF
    return crc


@dataclass(frozen=True)
class DecodedStatus:
    header_nibble: int
    header_valid: bool
    loff_statp: int
    loff_statn: int
    gpio: int


def decode_status_word(status: bytes) -> DecodedStatus:
    """Decode TI ADS1299 24-bit status word: 1100 + LOFF_STATP[7:0] + LOFF_STATN[7:0] + GPIO[4:1]."""
    if len(status) != 3:
        raise ValueError(f"Expected 3 status bytes, got {len(status)}")
    b0, b1, b2 = status[0], status[1], status[2]
    nibble = (b0 >> 4) & 0x0F
    loff_p = ((b0 & 0x0F) << 4) | ((b1 >> 4) & 0x0F)
    loff_n = ((b1 & 0x0F) << 4) | ((b2 >> 4) & 0x0F)
    gpio = b2 & 0x0F
    return DecodedStatus(
        header_nibble=nibble,
        header_valid=(nibble == 0x0C),
        loff_statp=loff_p,
        loff_statn=loff_n,
        gpio=gpio,
    )


def make_packet_flags(
    device_index: int = 0,
    device_count: int = 1,
    *,
    overflow: bool = False,
    alert: bool = False,
) -> int:
    if not 1 <= device_count <= 8 or not 0 <= device_index < device_count:
        raise ValueError("device_count must be 1..8 and 0 <= device_index < device_count")
    flags = (device_index & FLAG_DEV_INDEX_MASK) | (((device_count - 1) << FLAG_DEV_COUNT_SHIFT) & FLAG_DEV_COUNT_MASK)
    if overflow:
        flags |= FLAG_OVERFLOW
    if alert:
        flags |= FLAG_ALERT
    return flags


def parse_packet_flags(flags: int) -> dict[str, int | bool]:
    return {
        "device_index": flags & FLAG_DEV_INDEX_MASK,
        "device_count": ((flags & FLAG_DEV_COUNT_MASK) >> FLAG_DEV_COUNT_SHIFT) + 1,
        "overflow": bool(flags & FLAG_OVERFLOW),
        "alert": bool(flags & FLAG_ALERT),
    }


def codes_to_uv(
    channels: tuple[int, ...] | list[int],
    *,
    vref_volts: float = 4.5,
    gain: float = 24.0,
) -> tuple[float, ...]:
    if vref_volts <= 0 or gain <= 0:
        raise ValueError("vref_volts and gain must be positive")
    scale_uv = (vref_volts / (gain * FULL_SCALE_COUNTS)) * 1e6
    return tuple(c * scale_uv for c in channels)


@dataclass
class Frame:
    version: int
    flags: int
    sequence: int
    timestamp_us: int
    status: bytes
    channels: tuple[int, ...]

    def decoded_status(self) -> DecodedStatus:
        return decode_status_word(self.status)

    def channels_uv(self, vref_volts: float = 4.5, gain: float = 24.0) -> tuple[float, ...]:
        return codes_to_uv(self.channels, vref_volts=vref_volts, gain=gain)


def decode_packet(packet: bytes) -> Frame:
    if len(packet) != PACKET_LEN:
        raise ValueError(f"Expected {PACKET_LEN} bytes, got {len(packet)}")
    if packet[:2] != SYNC:
        raise ValueError("Bad sync word")
    if packet[2] != SUPPORTED_VERSION:
        raise ValueError(f"Unsupported protocol version: 0x{packet[2]:02X}")

    body = packet[2:-2]
    expected = int.from_bytes(packet[-2:], "little")
    actual = crc16_ccitt(body)
    if actual != expected:
        raise ValueError(f"CRC mismatch: expected 0x{expected:04X}, got 0x{actual:04X}")

    version, flags, sequence, timestamp_us = struct.unpack_from("<BBII", body, 0)
    status = bytes(body[10:13])
    channels = struct.unpack_from("<8i", body, 13)
    return Frame(version, flags, sequence, timestamp_us, status, channels)


def encode_packet(frame: Frame) -> bytes:
    if len(frame.status) != 3 or len(frame.channels) != 8:
        raise ValueError("Need 3 status bytes and 8 channels")
    if not 0 <= frame.version <= 0xFF or not 0 <= frame.flags <= 0xFF:
        raise ValueError("version and flags must be uint8")
    body = struct.pack(
        "<BBII",
        frame.version,
        frame.flags,
        frame.sequence & 0xFFFFFFFF,
        frame.timestamp_us & 0xFFFFFFFF,
    )
    body += bytes(frame.status)
    body += struct.pack("<8i", *frame.channels)
    crc = crc16_ccitt(body)
    return SYNC + body + crc.to_bytes(2, "little")


class PacketStreamDecoder:
    """Stateful chunked byte-stream resynchronizer with CRC and resync counters."""

    def __init__(self) -> None:
        self._buf = bytearray()
        self.valid_packets = 0
        self.crc_errors = 0
        self.resync_bytes = 0

    @property
    def buffered_bytes(self) -> int:
        return len(self._buf)

    def feed(self, chunk: bytes) -> list[Frame]:
        if not chunk:
            return []
        self._buf.extend(chunk)
        frames: list[Frame] = []
        prefix = bytes([SYNC[0], SYNC[1], SUPPORTED_VERSION])

        while len(self._buf) >= PACKET_LEN:
            idx = self._buf.find(prefix)
            if idx < 0:
                keep = min(2, len(self._buf))
                drop = len(self._buf) - keep
                if drop > 0:
                    self.resync_bytes += drop
                    del self._buf[:drop]
                break
            if idx > 0:
                self.resync_bytes += idx
                del self._buf[:idx]
            if len(self._buf) < PACKET_LEN:
                break
            candidate = bytes(self._buf[:PACKET_LEN])
            try:
                frame = decode_packet(candidate)
            except ValueError:
                self.crc_errors += 1
                del self._buf[:1]
                continue
            del self._buf[:PACKET_LEN]
            self.valid_packets += 1
            frames.append(frame)
        return frames
