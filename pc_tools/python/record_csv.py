"""Record ADS1299-Core host packets from serial to microvolt CSV (and optional .bin).

Outputs calibrated microvolt columns (`ch1_uv..ch8_uv`) by default so recordings
load directly into `ads1299_eeg.load_channel_csv()` without ADC-code unit errors.
"""

from __future__ import annotations

import argparse
import csv
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
if str(HERE) not in sys.path:
    sys.path.insert(0, str(HERE))

from packet import encode_packet  # noqa: E402
from serial_reader import packets_from_serial  # noqa: E402


def main() -> int:
    ap = argparse.ArgumentParser(description="Record ADS1299 serial stream to CSV (and optional .bin)")
    ap.add_argument("port", help="Serial port (e.g. /dev/ttyACM0, COM5, or loop://)")
    ap.add_argument("output", help="Output CSV file path")
    ap.add_argument("--baud", type=int, default=921600)
    ap.add_argument("--vref", type=float, default=4.5, help="ADS1299 reference voltage (V)")
    ap.add_argument("--gain", type=float, default=24.0, help="ADS1299 PGA gain")
    ap.add_argument("--raw-codes", action="store_true", help="Write raw 24-bit signed codes as code_ch1..code_ch8 instead of uV")
    ap.add_argument("--bin-out", default="", help="Optional path to mirror raw 49-byte packets (.bin)")
    ap.add_argument("--limit", type=int, default=0, help="Max packets to record (0 = unlimited)")
    args = ap.parse_args()

    ch_cols = [f"code_ch{i}" for i in range(1, 9)] if args.raw_codes else [f"ch{i}_uv" for i in range(1, 9)]
    header = ["sequence", "timestamp_us", "flags", "status_hex"] + ch_cols

    bin_fp = Path(args.bin_out).open("wb") if args.bin_out else None
    gaps = 0
    last_seq = None
    count = 0

    try:
        with open(args.output, "w", newline="", encoding="utf-8") as f:
            writer = csv.writer(f)
            writer.writerow(header)
            for frame in packets_from_serial(args.port, args.baud):
                if last_seq is not None and frame.sequence != ((last_seq + 1) & 0xFFFFFFFF):
                    gaps += 1
                last_seq = frame.sequence
                if bin_fp is not None:
                    bin_fp.write(encode_packet(frame))
                vals = (
                    list(frame.channels)
                    if args.raw_codes
                    else [round(v, 4) for v in frame.channels_uv(vref_volts=args.vref, gain=args.gain)]
                )
                writer.writerow([frame.sequence, frame.timestamp_us, frame.flags, frame.status.hex(), *vals])
                count += 1
                if count % 250 == 0:
                    f.flush()
                    print(f"Recorded {count} frames (sequence_gaps={gaps})")
                if args.limit and count >= args.limit:
                    break
    finally:
        if bin_fp is not None:
            bin_fp.close()

    print(f"Finished recording {count} frames -> {args.output} (sequence_gaps={gaps})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
