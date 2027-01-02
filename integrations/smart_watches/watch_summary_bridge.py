#!/usr/bin/env python3
"""Compact 20-byte BLE GATT / smartwatch summary codec for ADS1299 streams.

Smartwatches and wrist wearables rarely need raw 250 SPS x 8-channel 24-bit EEG
over constrained BLE links. This reference codec summarizes each 1-second epoch
into an exact 20-byte binary GATT notification (fitting inside the baseline
23-byte BLE ATT MTU without fragmentation) with CRC-8 integrity.
"""

from __future__ import annotations

import argparse
from dataclasses import dataclass
import math
import struct

SUMMARY_MAGIC = 0xA9
SUMMARY_LEN = 20


def crc8_atm(data: bytes) -> int:
    crc = 0x00
    for byte in data:
        crc ^= byte
        for _ in range(8):
            crc = ((crc << 1) ^ 0x07) & 0xFF if (crc & 0x80) else (crc << 1) & 0xFF
    return crc


@dataclass(frozen=True)
class WatchSummaryPacket:
    sequence_16: int
    loff_mask: int
    quality_mask: int
    mean_rms_uv: float
    alpha_rel_pct: float
    theta_rel_pct: float
    beta_rel_pct: float
    focus_index: float
    battery_pct: int


def encode_watch_summary(pkt: WatchSummaryPacket) -> bytes:
    body = struct.pack(
        "<BHBBHHHHHB3x",
        SUMMARY_MAGIC,
        pkt.sequence_16 & 0xFFFF,
        pkt.loff_mask & 0xFF,
        pkt.quality_mask & 0xFF,
        min(65535, max(0, int(round(pkt.mean_rms_uv * 100.0)))),
        min(10000, max(0, int(round(pkt.alpha_rel_pct * 100.0)))),
        min(10000, max(0, int(round(pkt.theta_rel_pct * 100.0)))),
        min(10000, max(0, int(round(pkt.beta_rel_pct * 100.0)))),
        min(10000, max(0, int(round(pkt.focus_index * 1000.0)))),
        min(100, max(0, int(pkt.battery_pct))),
    )
    assert len(body) == SUMMARY_LEN - 1
    return body + bytes([crc8_atm(body)])


def decode_watch_summary(raw: bytes) -> WatchSummaryPacket:
    if len(raw) != SUMMARY_LEN or raw[0] != SUMMARY_MAGIC:
        raise ValueError("Invalid 20-byte ADS1299 watch summary frame")
    if crc8_atm(raw[:-1]) != raw[-1]:
        raise ValueError("Watch summary CRC-8 mismatch")
    _, seq16, loff, qual, rms_c, a_c, t_c, b_c, foc_c, batt = struct.unpack("<BHBBHHHHHB3x", raw[:-1])
    return WatchSummaryPacket(
        sequence_16=seq16,
        loff_mask=loff,
        quality_mask=qual,
        mean_rms_uv=rms_c / 100.0,
        alpha_rel_pct=a_c / 100.0,
        theta_rel_pct=t_c / 100.0,
        beta_rel_pct=b_c / 100.0,
        focus_index=foc_c / 1000.0,
        battery_pct=batt,
    )


def main() -> int:
    ap = argparse.ArgumentParser(description="ADS1299 20-byte BLE GATT smartwatch summary codec check")
    ap.add_argument("--self-test", action="store_true", help="Run round-trip codec verification")
    args = ap.parse_args()

    sample = WatchSummaryPacket(
        sequence_16=1024,
        loff_mask=0x00,
        quality_mask=0xFF,
        mean_rms_uv=14.85,
        alpha_rel_pct=46.20,
        theta_rel_pct=18.50,
        beta_rel_pct=21.10,
        focus_index=1.141,
        battery_pct=88,
    )
    wire = encode_watch_summary(sample)
    recovered = decode_watch_summary(wire)
    if args.self_test:
        assert len(wire) == 20
        assert math.isclose(recovered.alpha_rel_pct, sample.alpha_rel_pct, abs_tol=0.01)
    print(f"20-byte BLE GATT payload: {wire.hex()} -> {recovered}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
