#!/usr/bin/env python3
"""Inspect, CRC-verify, summarize, and convert canonical 49-byte ADS1299 binary
packet streams (.bin) produced by MCU, FPGA, Linux SBC, or synthetic datasets.

Zero third-party dependencies (standard library only).
"""

from __future__ import annotations

import argparse
import math
import struct
from pathlib import Path

SYNC0 = 0xA5
SYNC1 = 0x5A
VERSION = 0x00
PACKET_SIZE = 49
FULL_SCALE = float(1 << 23)


def crc16_ccitt_false(data: bytes) -> int:
    crc = 0xFFFF
    for b in data:
        crc ^= b << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if (crc & 0x8000) else (crc << 1) & 0xFFFF
    return crc


def parse_stream(raw: bytes):
    idx = 0
    n = len(raw)
    bad_crc = 0
    resyncs = 0
    while idx + PACKET_SIZE <= n:
        if raw[idx] != SYNC0 or raw[idx + 1] != SYNC1 or raw[idx + 2] != VERSION:
            idx += 1
            resyncs += 1
            continue
        frame = raw[idx : idx + PACKET_SIZE]
        exp_crc = struct.unpack_from("<H", frame, 47)[0]
        got_crc = crc16_ccitt_false(frame[2:47])
        if exp_crc != got_crc:
            bad_crc += 1
            idx += 1
            continue
        flags = frame[3]
        seq, ts_us = struct.unpack_from("<II", frame, 4)
        status = frame[12:15]
        channels = struct.unpack_from("<8i", frame, 15)
        yield flags, seq, ts_us, status, channels
        idx += PACKET_SIZE
    return bad_crc, resyncs


def main() -> int:
    ap = argparse.ArgumentParser(description="ADS1299 49-byte binary packet inspector & CSV converter")
    ap.add_argument("input_bin", help="Path to 49-byte binary packet file (.bin)")
    ap.add_argument("--vref", type=float, default=4.5, help="Reference voltage (V)")
    ap.add_argument("--gain", type=float, default=24.0, help="PGA gain")
    ap.add_argument("--csv", default="", help="Optional output CSV path")
    ap.add_argument("--summary", action="store_true", help="Print per-channel microvolt summary")
    args = ap.parse_args()

    raw = Path(args.input_bin).read_bytes()
    scale_uv = (args.vref / (args.gain * FULL_SCALE)) * 1e6

    count = 0
    gaps = 0
    bad_headers = 0
    last_seq = None
    mins = [float("inf")] * 8
    maxs = [float("-inf")] * 8
    sums = [0.0] * 8
    sumsq = [0.0] * 8

    csv_fp = Path(args.csv).open("w", encoding="utf-8") if args.csv else None
    if csv_fp:
        csv_fp.write("seq,timestamp_us,flags,status_hex,ch1_uv,ch2_uv,ch3_uv,ch4_uv,ch5_uv,ch6_uv,ch7_uv,ch8_uv\n")

    try:
        for flags, seq, ts_us, status, ch in parse_stream(raw):
            if last_seq is not None and seq != ((last_seq + 1) & 0xFFFFFFFF):
                gaps += 1
            last_seq = seq
            if (status[0] & 0xF0) != 0xC0:
                bad_headers += 1
            uvs = [c * scale_uv for c in ch]
            for i, u in enumerate(uvs):
                if u < mins[i]:
                    mins[i] = u
                if u > maxs[i]:
                    maxs[i] = u
                sums[i] += u
                sumsq[i] += u * u
            if csv_fp:
                vals = ",".join(f"{u:.3f}" for u in uvs)
                csv_fp.write(f"{seq},{ts_us},{flags},{status.hex()},{vals}\n")
            count += 1
    finally:
        if csv_fp:
            csv_fp.close()

    print(f"Packets OK: {count} | sequence_gaps={gaps} | bad_status_headers={bad_headers}")
    if args.summary and count > 0:
        for i in range(8):
            mean = sums[i] / count
            var = max(0.0, (sumsq[i] / count) - mean * mean)
            rms = math.sqrt(var)
            print(
                f"  CH{i + 1}: mean={mean:9.2f} uV | rms={rms:8.2f} uV | "
                f"pp={maxs[i] - mins[i]:9.2f} uV"
            )
    return 0 if count > 0 and gaps == 0 and bad_headers == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
