#!/usr/bin/env python3
"""Headless cross-platform terminal inspector for 49-byte ADS1299 streams.

Runs on Windows, macOS, and Linux terminals without GUI dependencies (no Qt,
no matplotlib). Accepts either a 49-byte `.bin` capture (`--bin-file`) or a
built-in synthetic calibration stream (`--simulate`) and prints a compact
engineering dashboard of channel RMS (µV), peak-to-peak amplitude, LOFF
electrode contact status, and CRC integrity.
"""

from __future__ import annotations

import argparse
import math
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
PC_PYTHON = ROOT / "pc_tools" / "python"
if str(PC_PYTHON) not in sys.path:
    sys.path.insert(0, str(PC_PYTHON))

from packet import Frame, PacketStreamDecoder, codes_to_uv, encode_packet  # noqa: E402


def _make_simulated_stream(n_frames: int = 250) -> bytes:
    out = bytearray()
    for seq in range(n_frames):
        t = seq / 250.0
        ch = [int(round(650.0 * math.sin(2.0 * math.pi * (8.0 + i) * t))) for i in range(8)]
        out.extend(encode_packet(Frame(0, 0, seq, seq * 4000, b"\xC0\x00\x00", tuple(ch))))
    return bytes(out)


def main() -> int:
    ap = argparse.ArgumentParser(description="Headless desktop terminal ADS1299 stream inspector")
    ap.add_argument("--bin-file", default="", help="Path to 49-byte .bin capture")
    ap.add_argument("--simulate", action="store_true", help="Inspect synthetic 1-second 250 SPS stream")
    ap.add_argument("--vref", type=float, default=4.5)
    ap.add_argument("--gain", type=float, default=24.0)
    args = ap.parse_args()

    if not args.bin_file and not args.simulate:
        ap.error("Specify --bin-file <path> or --simulate")

    raw = Path(args.bin_file).read_bytes() if args.bin_file else _make_simulated_stream(250)
    dec = PacketStreamDecoder()
    frames = dec.feed(raw)
    if not frames:
        raise SystemExit("No valid 49-byte packets decoded")

    n = len(frames)
    sums = [0.0] * 8
    sumsq = [0.0] * 8
    loff_union = 0
    for fr in frames:
        st = fr.decoded_status()
        loff_union |= st.loff_statp | st.loff_statn
        uvs = codes_to_uv(fr.channels, vref_volts=args.vref, gain=args.gain)
        for ch, u in enumerate(uvs):
            sums[ch] += u
            sumsq[ch] += u * u

    print(f"ADS1299 Desktop Stream Inspector | frames={n} | crc_errors={dec.crc_errors} | resync_bytes={dec.resync_bytes}")
    for ch in range(8):
        mean = sums[ch] / n
        rms = math.sqrt(max(0.0, sumsq[ch] / n - mean * mean))
        contact = "LOFF_WARN" if (loff_union & (1 << ch)) else "OK"
        bar = "#" * min(24, max(1, int(round(rms / 2.0))))
        print(f"  CH{ch + 1} [{contact:<9}] {rms:7.2f} uVrms | {bar}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
