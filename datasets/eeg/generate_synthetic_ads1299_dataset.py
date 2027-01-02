#!/usr/bin/env python3
"""Generate deterministic synthetic 8-channel ADS1299 EEG/BCI datasets in
canonical 49-byte CRC-16 binary packet format (.bin), microvolt CSV (.csv),
and optional BIDS-EEG sidecars (_eeg.json, _channels.tsv, _events.tsv).

Zero third-party dependencies (standard library only). Output files work directly
with:
  - pc_tools/python/packet_replay.py (CSV / EDF / BIDS export)
  - pc_tools/python/packet.py
  - pc_tools/python/fct_bench_runner.py
  - firmware/transport/lsl/ads1299_lsl_bridge.py
  - integrations/open_edge_systems/linux_gateway/gateway.py
  - eeg_analysis/python/ and bci/ pipelines
"""

from __future__ import annotations

import argparse
import json
import math
import random
import struct
from pathlib import Path

SYNC0 = 0xA5
SYNC1 = 0x5A
VERSION = 0x00
FULL_SCALE = float(1 << 23)

MONTAGE_CHANNELS: dict[str, tuple[str, ...]] = {
    "alpha": ("Fp1", "Fp2", "C3", "C4", "P7", "P8", "O1", "O2"),
    "ssvep": ("PO7", "PO3", "POz", "PO4", "PO8", "O1", "Oz", "O2"),
    "p300": ("Fz", "Cz", "P3", "Pz", "P4", "PO7", "PO8", "Oz"),
    "mi": ("FC3", "FCz", "FC4", "C3", "Cz", "C4", "CP3", "CP4"),
    "test_signal": ("CH1", "CH2", "CH3", "CH4", "CH5", "CH6", "CH7", "CH8"),
    "input_short": ("CH1", "CH2", "CH3", "CH4", "CH5", "CH6", "CH7", "CH8"),
}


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


def build_status_bytes(loff_p: int = 0, loff_n: int = 0, gpio: int = 0) -> bytes:
    b0 = 0xC0 | ((loff_p >> 4) & 0x0F)
    b1 = ((loff_p & 0x0F) << 4) | ((loff_n >> 4) & 0x0F)
    b2 = ((loff_n & 0x0F) << 4) | (gpio & 0x0F)
    return bytes((b0, b1, b2))


def encode_packet(
    seq: int,
    ts_us: int,
    channels: list[int],
    flags: int = 0,
    status: bytes = b"\xC0\x00\x00",
) -> bytes:
    body = struct.pack(
        "<BBBBII3s8i",
        SYNC0,
        SYNC1,
        VERSION,
        flags & 0xFF,
        seq & 0xFFFFFFFF,
        ts_us & 0xFFFFFFFF,
        status,
        *channels,
    )
    crc = crc16_ccitt_false(body[2:])
    return body + struct.pack("<H", crc)


def synthesize_sample_uv(
    paradigm: str,
    t_s: float,
    rng: random.Random,
    *,
    mains_hz: float = 50.0,
    artifacts: set[str] | None = None,
) -> tuple[list[float], int, int]:
    """Return (8-channel uV values, loff_p_mask, gpio_trigger_bits)."""
    art = artifacts or set()
    ch_uv: list[float] = []
    gpio = 0
    loff_p = 0x80 if ("leadoff" in art and t_s >= 1.5) else 0x00

    # Periodic frontal blink at t = 1.1s, 3.1s, ... when requested
    blink_phase = (t_s - 1.1) % 2.0
    blink_uv = (
        130.0 * math.exp(-0.5 * ((blink_phase - 0.12) / 0.055) ** 2)
        if ("blink" in art and 0.0 <= blink_phase <= 0.30)
        else 0.0
    )

    if paradigm == "p300" and (t_s % 2.0) < 0.02:
        gpio |= 0x01
    elif paradigm == "mi" and (t_s % 2.0) < 0.02:
        gpio |= 0x02 if (int(t_s / 2.0) % 2 == 1) else 0x01

    for ch in range(8):
        noise = rng.gauss(0.0, 1.5)
        mains = (4.0 * math.sin(2.0 * math.pi * mains_hz * t_s)) if mains_hz > 0 else 0.0
        if paradigm == "alpha":
            amp = 28.0 if ch in (6, 7) else 8.0
            sig = amp * math.sin(2.0 * math.pi * 10.0 * t_s + ch * 0.15)
        elif paradigm == "ssvep":
            amp = 22.0 if ch >= 4 else 5.0
            sig = amp * math.sin(2.0 * math.pi * 12.0 * t_s) + 0.4 * amp * math.sin(
                2.0 * math.pi * 24.0 * t_s
            )
        elif paradigm == "p300":
            phase = t_s % 2.0
            p300 = 18.0 * math.exp(-0.5 * ((phase - 0.30) / 0.045) ** 2) if ch in (1, 2, 3, 4) else 0.0
            sig = p300 + 6.0 * math.sin(2.0 * math.pi * 9.5 * t_s + ch * 0.3)
        elif paradigm == "mi":
            env = 0.35 if (int(t_s / 2.0) % 2 == 1 and ch == 3) else 1.0
            sig = env * (
                16.0 * math.sin(2.0 * math.pi * 10.5 * t_s)
                + 8.0 * math.sin(2.0 * math.pi * 20.0 * t_s)
            )
        elif paradigm == "input_short":
            # TI SBAS499C input-short noise floor (~0.18 uV_rms @ 250 SPS, Gain=24)
            sig = 0.0
            mains = 0.0
            noise = rng.gauss(0.0, 0.18)
        else:
            # TI SBAS499C 1x internal calibration square wave: +-(VREFP-VREFN)/2400 = +-1875 uV at VREF=4.5V
            sig = 1875.0 if (int(t_s * 2.0) % 2 == 0) else -1875.0
            mains = 0.0
            noise = rng.gauss(0.0, 0.25)

        extra = 0.0
        if blink_uv and ch in (0, 1):
            extra += blink_uv
        if "emg" in art and ch in (0, 1, 4) and 2.0 <= (t_s % 4.0) <= 2.6:
            extra += rng.gauss(0.0, 22.0)
        if (loff_p & (1 << ch)) != 0:
            extra += 450.0 * math.sin(2.0 * math.pi * max(mains_hz, 50.0) * t_s)

        ch_uv.append(sig + mains + noise + extra)
    return ch_uv, loff_p, gpio


def main() -> int:
    ap = argparse.ArgumentParser(description="Generate synthetic ADS1299 EEG/BCI dataset")
    ap.add_argument(
        "--paradigm",
        choices=("alpha", "ssvep", "p300", "mi", "test_signal", "input_short"),
        default="alpha",
    )
    ap.add_argument("--srate", type=float, default=250.0, help="Sampling rate in Hz")
    ap.add_argument("--seconds", type=float, default=4.0, help="Duration in seconds")
    ap.add_argument("--vref", type=float, default=4.5, help="ADS1299 reference voltage in V")
    ap.add_argument("--gain", type=float, default=24.0, help="ADS1299 PGA gain")
    ap.add_argument("--mains-hz", type=float, default=50.0, help="Mains interference frequency (0, 50, or 60)")
    ap.add_argument(
        "--artifacts",
        default="",
        help="Comma-separated optional artifacts: blink,emg,leadoff",
    )
    ap.add_argument("--bids", action="store_true", help="Also emit BIDS-like *_eeg.json, *_channels.tsv & *_events.tsv")
    ap.add_argument("--seed", type=int, default=42, help="Deterministic RNG seed")
    ap.add_argument("--out-prefix", required=True, help="Output path prefix (creates .bin and .csv)")
    args = ap.parse_args()

    n_samples = int(round(args.srate * args.seconds))
    period_us = int(round(1_000_000.0 / args.srate))
    rng = random.Random(args.seed)
    artifacts = {tok.strip().lower() for tok in args.artifacts.split(",") if tok.strip()}

    prefix = Path(args.out_prefix)
    prefix.parent.mkdir(parents=True, exist_ok=True)
    bin_path = prefix.with_suffix(".bin")
    csv_path = prefix.with_suffix(".csv")
    events: list[tuple[float, float, str, int]] = []

    with bin_path.open("wb") as f_bin, csv_path.open("w", encoding="utf-8") as f_csv:
        f_csv.write("seq,timestamp_us,ch1_uv,ch2_uv,ch3_uv,ch4_uv,ch5_uv,ch6_uv,ch7_uv,ch8_uv\n")
        prev_gpio = 0
        for seq in range(n_samples):
            t_s = seq / args.srate
            ts_us = seq * period_us
            ch_uv, loff_p, gpio = synthesize_sample_uv(
                args.paradigm, t_s, rng, mains_hz=args.mains_hz, artifacts=artifacts
            )
            if gpio and not prev_gpio:
                ev_type = f"{args.paradigm}_trig_{gpio}"
                events.append((round(t_s, 4), 0.5, ev_type, seq))
            prev_gpio = gpio

            ch_counts = [uv_to_counts(u, vref_v=args.vref, gain=args.gain) for u in ch_uv]
            status = build_status_bytes(loff_p=loff_p, loff_n=0, gpio=gpio)
            f_bin.write(encode_packet(seq, ts_us, ch_counts, status=status))
            vals = ",".join(f"{u:.3f}" for u in ch_uv)
            f_csv.write(f"{seq},{ts_us},{vals}\n")

    if args.bids:
        names = MONTAGE_CHANNELS[args.paradigm]
        meta = {
            "TaskName": args.paradigm,
            "Manufacturer": "Texas Instruments / ADS1299-Core-SDK (Synthetic)",
            "SamplingFrequency": args.srate,
            "PowerLineFrequency": args.mains_hz,
            "EEGReference": "SRB1",
            "EEGChannelCount": 8,
            "ADS1299VRefVolts": args.vref,
            "ADS1299PGAGain": args.gain,
            "InjectedArtifacts": sorted(artifacts),
        }
        (prefix.parent / f"{prefix.name}_eeg.json").write_text(
            json.dumps(meta, indent=2) + "\n", encoding="utf-8"
        )
        ch_lines = ["name\ttype\tunits\tsampling_frequency\tstatus"] + [
            f"{n}\tEEG\tuV\t{args.srate:g}\tgood" for n in names
        ]
        (prefix.parent / f"{prefix.name}_channels.tsv").write_text("\n".join(ch_lines) + "\n", encoding="utf-8")
        ev_lines = ["onset\tduration\ttrial_type\tsample"] + [
            f"{o:.4f}\t{d:.3f}\t{tt}\t{smp}" for o, d, tt, smp in events
        ]
        (prefix.parent / f"{prefix.name}_events.tsv").write_text("\n".join(ev_lines) + "\n", encoding="utf-8")

    print(
        f"Generated {args.paradigm} dataset: {n_samples} samples @ {args.srate:.1f} Hz -> "
        f"{bin_path} ({bin_path.stat().st_size} bytes) & {csv_path}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
