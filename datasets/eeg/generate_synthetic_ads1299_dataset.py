#!/usr/bin/env python3
"""Generate deterministic synthetic 8-channel ADS1299 EEG/BCI datasets in BOTH
canonical 49-byte CRC-16 binary packet format (.bin) and microvolt CSV (.csv).

Zero third-party dependencies (standard library only). Output files work directly
with:
  - pc_tools/python/packet_replay.py
  - pc_tools/python/packet.py
  - firmware/transport/lsl/ads1299_lsl_bridge.py
  - eeg_analysis/python/ and bci/ pipelines
"""

from __future__ import annotations

import argparse
import math
import random
import struct
from pathlib import Path

SYNC0 = 0xA5
SYNC1 = 0x5A
VERSION = 0x00
FULL_SCALE = float(1 << 23)


def crc16_ccitt_false(data: bytes) -> int:
    crc = 0xFFFF
    for b in data:
        crc ^= b << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if (crc & 0x8000) else (crc << 1) & 0xFFFF
    return crc


def uv_to_counts(uv: float, vref_v: float = 4.5, gain: float = 24.0) -> int:
    scale_uv = (vref_v / (gain * FULL_SCALE)) * 1e6
    val = int(round(uv / scale_uv))
    return max(-8388608, min(8388607, val))


def encode_packet(seq: int, ts_us: int, channels: list[int], flags: int = 0) -> bytes:
    body = struct.pack(
        "<BBBBII3s8i",
        SYNC0,
        SYNC1,
        VERSION,
        flags,
        seq & 0xFFFFFFFF,
        ts_us & 0xFFFFFFFF,
        b"\xC0\x00\x00",
        *channels,
    )
    crc = crc16_ccitt_false(body[2:])
    return body + struct.pack("<H", crc)


def synthesize_sample_uv(paradigm: str, t_s: float, rng: random.Random) -> list[float]:
    ch_uv = []
    for ch in range(8):
        noise = rng.gauss(0.0, 1.5)
        mains = 4.0 * math.sin(2.0 * math.pi * 50.0 * t_s)
        if paradigm == "alpha":
            # Strong 10 Hz occipital alpha on O1/O2 (channels 6, 7)
            amp = 28.0 if ch in (6, 7) else 8.0
            sig = amp * math.sin(2.0 * math.pi * 10.0 * t_s + ch * 0.15)
        elif paradigm == "ssvep":
            # 12 Hz fundamental + 24 Hz 2nd harmonic strongest on posterior channels
            amp = 22.0 if ch >= 4 else 5.0
            sig = amp * math.sin(2.0 * math.pi * 12.0 * t_s) + 0.4 * amp * math.sin(
                2.0 * math.pi * 24.0 * t_s
            )
        elif paradigm == "p300":
            # Periodic P300 positive deflection at t = 0.3s every 2.0s on Pz/Cz
            phase = t_s % 2.0
            p300 = 18.0 * math.exp(-0.5 * ((phase - 0.30) / 0.045) ** 2) if ch in (2, 3, 4) else 0.0
            sig = p300 + 6.0 * math.sin(2.0 * math.pi * 9.5 * t_s + ch * 0.3)
        elif paradigm == "mi":
            # Motor imagery mu (10 Hz) + beta (20 Hz) modulation on C3/C4 (ch 2, 3)
            env = 0.35 if (int(t_s / 2.0) % 2 == 1 and ch == 2) else 1.0
            sig = env * (
                16.0 * math.sin(2.0 * math.pi * 10.5 * t_s)
                + 8.0 * math.sin(2.0 * math.pi * 20.0 * t_s)
            )
        else:
            # ADS1299 internal calibration square wave (~1875 uVpp)
            sig = 937.5 if (int(t_s * 2.0) % 2 == 0) else -937.5
            mains = 0.0
            noise = rng.gauss(0.0, 0.3)
        ch_uv.append(sig + mains + noise)
    return ch_uv


def main() -> int:
    ap = argparse.ArgumentParser(description="Generate synthetic ADS1299 EEG/BCI dataset")
    ap.add_argument(
        "--paradigm",
        choices=("alpha", "ssvep", "p300", "mi", "test_signal"),
        default="alpha",
    )
    ap.add_argument("--srate", type=float, default=250.0, help="Sampling rate in Hz")
    ap.add_argument("--seconds", type=float, default=4.0, help="Duration in seconds")
    ap.add_argument("--seed", type=int, default=42, help="Deterministic RNG seed")
    ap.add_argument("--out-prefix", required=True, help="Output path prefix (creates .bin and .csv)")
    args = ap.parse_args()

    n_samples = int(round(args.srate * args.seconds))
    period_us = int(round(1_000_000.0 / args.srate))
    rng = random.Random(args.seed)

    prefix = Path(args.out_prefix)
    prefix.parent.mkdir(parents=True, exist_ok=True)
    bin_path = prefix.with_suffix(".bin")
    csv_path = prefix.with_suffix(".csv")

    with bin_path.open("wb") as f_bin, csv_path.open("w", encoding="utf-8") as f_csv:
        f_csv.write("seq,timestamp_us,ch1_uv,ch2_uv,ch3_uv,ch4_uv,ch5_uv,ch6_uv,ch7_uv,ch8_uv\n")
        for seq in range(n_samples):
            t_s = seq / args.srate
            ts_us = seq * period_us
            ch_uv = synthesize_sample_uv(args.paradigm, t_s, rng)
            ch_counts = [uv_to_counts(u) for u in ch_uv]
            f_bin.write(encode_packet(seq, ts_us, ch_counts))
            vals = ",".join(f"{u:.3f}" for u in ch_uv)
            f_csv.write(f"{seq},{ts_us},{vals}\n")

    print(
        f"Generated {args.paradigm} dataset: {n_samples} samples @ {args.srate:.1f} Hz -> "
        f"{bin_path} ({bin_path.stat().st_size} bytes) & {csv_path}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
