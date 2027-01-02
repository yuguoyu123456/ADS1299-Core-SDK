#!/usr/bin/env python3
"""Inspect, CRC-verify, summarize, and export canonical 49-byte ADS1299 binary
packet streams (.bin) to CSV, standard 16-bit EDF (European Data Format), and
BIDS-EEG metadata sidecars (_eeg.json + _channels.tsv).

Zero third-party dependencies (standard library only).
"""

from __future__ import annotations

import argparse
import json
import math
import struct
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
if str(HERE) not in sys.path:
    sys.path.insert(0, str(HERE))

from packet import FULL_SCALE_COUNTS, PacketStreamDecoder  # noqa: E402


def _ascii_field(text: str, width: int) -> bytes:
    encoded = text.encode("ascii", errors="replace")[:width]
    return encoded.ljust(width, b" ")


def export_edf(
    edf_path: Path,
    samples_uv: list[tuple[float, ...]],
    *,
    srate_hz: float = 250.0,
    channel_names: tuple[str, ...] = ("CH1", "CH2", "CH3", "CH4", "CH5", "CH6", "CH7", "CH8"),
) -> None:
    """Write a standard 16-bit European Data Format (.edf) file using stdlib only."""
    if not samples_uv:
        raise ValueError("Cannot export empty recording to EDF")
    ns = len(channel_names)
    rec_samples = max(1, int(round(srate_hz)))
    total_samples = len(samples_uv)
    n_records = int(math.ceil(total_samples / rec_samples))
    rec_duration = rec_samples / float(srate_hz)

    # Determine symmetric physical uV range covering data cleanly
    peak_uv = 100.0
    for row in samples_uv:
        for val in row:
            if abs(val) > peak_uv:
                peak_uv = abs(val)
    phys_max = float(min(187500.0, math.ceil(peak_uv * 1.15 / 100.0) * 100.0))
    phys_min = -phys_max
    dig_min, dig_max = -32768, 32767
    gain_dig_per_uv = (dig_max - dig_min) / (phys_max - phys_min)
    offset_dig = dig_max - phys_max * gain_dig_per_uv

    header_bytes = 256 * (1 + ns)
    hdr = bytearray()
    hdr += _ascii_field("0", 8)
    hdr += _ascii_field("X X X ADS1299_Research", 80)
    hdr += _ascii_field("Startdate 01-JAN-2027 X ADS1299_Core_SDK TI_ADS1299", 80)
    hdr += _ascii_field("01.01.27", 8)
    hdr += _ascii_field("00.00.00", 8)
    hdr += _ascii_field(str(header_bytes), 8)
    hdr += _ascii_field("", 44)  # continuous EDF
    hdr += _ascii_field(str(n_records), 8)
    hdr += _ascii_field(f"{rec_duration:.6g}", 8)
    hdr += _ascii_field(str(ns), 4)

    hdr += b"".join(_ascii_field(f"EEG {name}", 16) for name in channel_names)
    hdr += b"".join(_ascii_field("Ag/AgCl electrode", 80) for _ in range(ns))
    hdr += b"".join(_ascii_field("uV", 8) for _ in range(ns))
    hdr += b"".join(_ascii_field(f"{phys_min:.1f}", 8) for _ in range(ns))
    hdr += b"".join(_ascii_field(f"{phys_max:.1f}", 8) for _ in range(ns))
    hdr += b"".join(_ascii_field(str(dig_min), 8) for _ in range(ns))
    hdr += b"".join(_ascii_field(str(dig_max), 8) for _ in range(ns))
    hdr += b"".join(_ascii_field("HP:DC LP:Nyquist", 80) for _ in range(ns))
    hdr += b"".join(_ascii_field(str(rec_samples), 8) for _ in range(ns))
    hdr += b"".join(_ascii_field("", 32) for _ in range(ns))
    assert len(hdr) == header_bytes

    edf_path.parent.mkdir(parents=True, exist_ok=True)
    with edf_path.open("wb") as fp:
        fp.write(hdr)
        for rec in range(n_records):
            base = rec * rec_samples
            for ch in range(ns):
                vals = []
                for s_idx in range(rec_samples):
                    pos = base + s_idx
                    uv = samples_uv[pos][ch] if pos < total_samples else 0.0
                    d = int(round(uv * gain_dig_per_uv + offset_dig))
                    vals.append(max(-32768, min(32767, d)))
                fp.write(struct.pack(f"<{rec_samples}h", *vals))


def export_bids_sidecars(
    prefix: Path,
    *,
    srate_hz: float,
    vref_volts: float,
    gain: float,
    n_samples: int,
    channel_names: tuple[str, ...],
    loff_p_mask: int,
    loff_n_mask: int,
) -> None:
    prefix.parent.mkdir(parents=True, exist_ok=True)
    eeg_json = {
        "TaskName": prefix.name,
        "Manufacturer": "Texas Instruments / ADS1299-Core-SDK",
        "ManufacturersModelName": "ADS1299-8",
        "SamplingFrequency": srate_hz,
        "PowerLineFrequency": 50,
        "EEGReference": "SRB1",
        "EEGGround": "BIAS",
        "EEGChannelCount": len(channel_names),
        "RecordingDuration": round(n_samples / max(srate_hz, 1e-9), 4),
        "RecordingType": "continuous",
        "SoftwareFilters": "n/a",
        "ADS1299VRefVolts": vref_volts,
        "ADS1299PGAGain": gain,
    }
    (prefix.parent / f"{prefix.name}_eeg.json").write_text(
        json.dumps(eeg_json, indent=2) + "\n", encoding="utf-8"
    )
    lines = ["name\ttype\tunits\tsampling_frequency\tstatus"]
    for idx, name in enumerate(channel_names):
        off = bool((loff_p_mask | loff_n_mask) & (1 << idx))
        status = "bad" if off else "good"
        lines.append(f"{name}\tEEG\tuV\t{srate_hz:g}\t{status}")
    (prefix.parent / f"{prefix.name}_channels.tsv").write_text("\n".join(lines) + "\n", encoding="utf-8")


def main() -> int:
    ap = argparse.ArgumentParser(description="ADS1299 49-byte binary packet inspector & CSV/EDF/BIDS converter")
    ap.add_argument("input_bin", help="Path to 49-byte binary packet file (.bin)")
    ap.add_argument("--vref", type=float, default=4.5, help="Reference voltage (V)")
    ap.add_argument("--gain", type=float, default=24.0, help="PGA gain")
    ap.add_argument("--srate", type=float, default=250.0, help="Nominal sampling rate (Hz) for EDF/BIDS")
    ap.add_argument("--csv", default="", help="Optional output CSV path")
    ap.add_argument("--edf", default="", help="Optional output 16-bit EDF path (.edf)")
    ap.add_argument("--bids-prefix", default="", help="Optional BIDS sidecar output prefix (writes *_eeg.json & *_channels.tsv)")
    ap.add_argument("--summary", action="store_true", help="Print per-channel microvolt & lead-off summary")
    args = ap.parse_args()

    raw = Path(args.input_bin).read_bytes()
    scale_uv = (args.vref / (args.gain * FULL_SCALE_COUNTS)) * 1e6

    decoder = PacketStreamDecoder()
    frames = decoder.feed(raw)
    trailing_bytes = decoder.buffered_bytes

    count = len(frames)
    gaps = 0
    bad_headers = 0
    loff_p_union = 0
    loff_n_union = 0
    gpio_union = 0
    last_seq = None
    mins = [float("inf")] * 8
    maxs = [float("-inf")] * 8
    sums = [0.0] * 8
    sumsq = [0.0] * 8
    all_uv: list[tuple[float, ...]] = [] if args.edf else []

    csv_fp = Path(args.csv).open("w", encoding="utf-8") if args.csv else None
    if csv_fp:
        csv_fp.write("seq,timestamp_us,flags,status_hex,ch1_uv,ch2_uv,ch3_uv,ch4_uv,ch5_uv,ch6_uv,ch7_uv,ch8_uv\n")

    try:
        for fr in frames:
            if last_seq is not None and fr.sequence != ((last_seq + 1) & 0xFFFFFFFF):
                gaps += 1
            last_seq = fr.sequence
            st = fr.decoded_status()
            if not st.header_valid:
                bad_headers += 1
            loff_p_union |= st.loff_statp
            loff_n_union |= st.loff_statn
            gpio_union |= st.gpio

            uvs = tuple(c * scale_uv for c in fr.channels)
            if args.edf:
                all_uv.append(uvs)
            for i, u in enumerate(uvs):
                if u < mins[i]:
                    mins[i] = u
                if u > maxs[i]:
                    maxs[i] = u
                sums[i] += u
                sumsq[i] += u * u
            if csv_fp:
                vals = ",".join(f"{u:.3f}" for u in uvs)
                csv_fp.write(f"{fr.sequence},{fr.timestamp_us},{fr.flags},{fr.status.hex()},{vals}\n")
    finally:
        if csv_fp:
            csv_fp.close()

    ch_names = tuple(f"CH{i + 1}" for i in range(8))
    if args.edf and count > 0:
        export_edf(Path(args.edf), all_uv, srate_hz=args.srate, channel_names=ch_names)
    if args.bids_prefix and count > 0:
        export_bids_sidecars(
            Path(args.bids_prefix),
            srate_hz=args.srate,
            vref_volts=args.vref,
            gain=args.gain,
            n_samples=count,
            channel_names=ch_names,
            loff_p_mask=loff_p_union,
            loff_n_mask=loff_n_union,
        )

    print(
        f"Packets OK: {count} | crc_errors={decoder.crc_errors} | resync_bytes={decoder.resync_bytes} | "
        f"trailing_bytes={trailing_bytes} | sequence_gaps={gaps} | bad_status_headers={bad_headers}"
    )
    if args.summary and count > 0:
        print(
            f"  Telemetry : LOFF_STATP=0x{loff_p_union:02X} | LOFF_STATN=0x{loff_n_union:02X} | GPIO=0x{gpio_union:X}"
        )
        for i in range(8):
            mean = sums[i] / count
            var = max(0.0, (sumsq[i] / count) - mean * mean)
            rms = math.sqrt(var)
            print(
                f"  CH{i + 1}: mean={mean:9.2f} uV | rms={rms:8.2f} uV | "
                f"pp={maxs[i] - mins[i]:9.2f} uV"
            )
    clean = (
        count > 0
        and decoder.crc_errors == 0
        and decoder.resync_bytes == 0
        and trailing_bytes == 0
        and gaps == 0
        and bad_headers == 0
    )
    return 0 if clean else 1


if __name__ == "__main__":
    raise SystemExit(main())
