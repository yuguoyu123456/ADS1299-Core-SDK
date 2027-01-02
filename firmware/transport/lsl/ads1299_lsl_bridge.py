#!/usr/bin/env python3
"""Host-side LSL bridge for ADS1299-Core-SDK 49-byte binary packets.

Reads versioned ADS1299 packets (defined in firmware/common/data_packet/ads1299_packet.h)
from a binary file, stdin, or TCP/serial stream, validates CRC-16/CCITT-FALSE,
tracks sequence gaps, converts 24-bit signed counts to microvolts, and publishes
8-channel float32 samples to Lab Streaming Layer (pylsl) when available.
"""

from __future__ import annotations

import argparse
import struct
import sys
from typing import Iterator, Tuple

SYNC0 = 0xA5
SYNC1 = 0x5A
PACKET_VERSION = 0x00
PACKET_SIZE = 49
FULL_SCALE_COUNTS = float(1 << 23)


def crc16_ccitt_false(data: bytes) -> int:
    crc = 0xFFFF
    for byte in data:
        crc ^= byte << 8
        for _ in range(8):
            if crc & 0x8000:
                crc = ((crc << 1) ^ 0x1021) & 0xFFFF
            else:
                crc = (crc << 1) & 0xFFFF
    return crc


def decode_packet(raw: bytes) -> Tuple[int, int, int, bytes, Tuple[int, ...]]:
    if len(raw) != PACKET_SIZE:
        raise ValueError(f"Expected {PACKET_SIZE} bytes, got {len(raw)}")
    if raw[0] != SYNC0 or raw[1] != SYNC1 or raw[2] != PACKET_VERSION:
        raise ValueError("Invalid ADS1299 packet sync or version")
    expected_crc = struct.unpack_from("<H", raw, PACKET_SIZE - 2)[0]
    actual_crc = crc16_ccitt_false(raw[2:-2])
    if expected_crc != actual_crc:
        raise ValueError(f"CRC mismatch: expected 0x{expected_crc:04X}, got 0x{actual_crc:04X}")
    flags = raw[3]
    seq, ts_us = struct.unpack_from("<II", raw, 4)
    status = raw[12:15]
    channels = struct.unpack_from("<8i", raw, 15)
    return flags, seq, ts_us, status, channels


def counts_to_uv(channels: Tuple[int, ...], vref_v: float = 4.5, gain: float = 24.0) -> Tuple[float, ...]:
    scale_uv = (vref_v / (gain * FULL_SCALE_COUNTS)) * 1e6
    return tuple(c * scale_uv for c in channels)


def iter_packets(stream) -> Iterator[bytes]:
    buf = bytearray()
    while True:
        chunk = stream.read(4096)
        if not chunk:
            break
        buf.extend(chunk)
        while len(buf) >= PACKET_SIZE:
            idx = buf.find(bytes([SYNC0, SYNC1, PACKET_VERSION]))
            if idx < 0:
                if len(buf) > 2:
                    del buf[:-2]
                break
            if idx > 0:
                del buf[:idx]
            if len(buf) < PACKET_SIZE:
                break
            candidate = bytes(buf[:PACKET_SIZE])
            try:
                decode_packet(candidate)
            except ValueError:
                del buf[:1]
                continue
            del buf[:PACKET_SIZE]
            yield candidate


def main() -> int:
    ap = argparse.ArgumentParser(description="ADS1299 49-byte packet -> LSL bridge")
    ap.add_argument("--input", default="-", help="Input binary stream path or '-' for stdin")
    ap.add_argument("--name", default="ADS1299-EEG", help="LSL stream name")
    ap.add_argument("--srate", type=float, default=250.0, help="Nominal sample rate (Hz)")
    ap.add_argument("--gain", type=float, default=24.0, help="ADS1299 PGA gain")
    ap.add_argument("--vref", type=float, default=4.5, help="ADS1299 reference voltage (V)")
    ap.add_argument("--dry-run", action="store_true", help="Decode and verify without pylsl")
    args = ap.parse_args()

    outlet = None
    if not args.dry_run:
        try:
            from pylsl import StreamInfo, StreamOutlet  # type: ignore
        except ImportError:
            print("pylsl is not installed; install pylsl or pass --dry-run.", file=sys.stderr)
            return 2
        info = StreamInfo(args.name, "EEG", 8, args.srate, "float32", f"ads1299-{args.name}")
        outlet = StreamOutlet(info)

    src = sys.stdin.buffer if args.input == "-" else open(args.input, "rb")
    last_seq = None
    packets = 0
    gaps = 0
    try:
        for raw in iter_packets(src):
            _, seq, ts_us, _, channels = decode_packet(raw)
            if last_seq is not None and seq != ((last_seq + 1) & 0xFFFFFFFF):
                gaps += 1
            last_seq = seq
            uv = counts_to_uv(channels, vref_v=args.vref, gain=args.gain)
            if outlet is not None:
                outlet.push_sample(list(uv), ts_us * 1e-6)
            packets += 1
    finally:
        if src is not sys.stdin.buffer:
            src.close()

    print(f"Processed {packets} packet(s), sequence gaps={gaps}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
