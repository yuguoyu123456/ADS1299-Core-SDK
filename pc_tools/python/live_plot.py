"""Live 8-channel microvolt viewer for the ADS1299-Core host protocol.

Supports live serial ports, offline `.bin` packet replay (`--bin-file`), and
zero-hardware synthetic demo streaming (`--simulate`). Uses an Okabe-Ito
colorblind-safe palette and retains the `FuncAnimation` handle required by
Matplotlib >= 3.8.
"""

from __future__ import annotations

import argparse
from collections import deque
import math
from pathlib import Path
import sys
from typing import Iterator

import matplotlib.pyplot as plt
from matplotlib.animation import FuncAnimation
import numpy as np

HERE = Path(__file__).resolve().parent
if str(HERE) not in sys.path:
    sys.path.insert(0, str(HERE))

from packet import Frame, PacketStreamDecoder, codes_to_uv  # noqa: E402

OKABE_ITO = (
    "#0072B2",
    "#D55E00",
    "#009E73",
    "#CC79A7",
    "#E69F00",
    "#56B4E9",
    "#882255",
    "#332288",
)


def _simulated_frames(fs: float) -> Iterator[Frame]:
    seq = 0
    dt_us = int(round(1_000_000.0 / fs))
    scale = (4.5 / (24.0 * float(1 << 23))) * 1e6
    while True:
        t = seq / fs
        codes = tuple(
            int(round((22.0 * math.sin(2.0 * math.pi * (8.0 + ch) * t) + 3.0 * math.sin(2.0 * math.pi * 50.0 * t)) / scale))
            for ch in range(8)
        )
        yield Frame(0, 0, seq & 0xFFFFFFFF, (seq * dt_us) & 0xFFFFFFFF, b"\xC0\x00\x00", codes)
        seq += 1


def _bin_file_frames(path: Path) -> Iterator[Frame]:
    decoder = PacketStreamDecoder()
    frames = decoder.feed(path.read_bytes())
    if not frames:
        raise ValueError(f"No valid 49-byte ADS1299 packets found in {path}")
    while True:
        for fr in frames:
            yield fr


def main() -> int:
    ap = argparse.ArgumentParser(description="ADS1299-Core live 8-channel microvolt viewer")
    ap.add_argument("port", nargs="?", default="", help="Serial port (e.g. /dev/ttyACM0 or COM5)")
    ap.add_argument("--baud", type=int, default=921600)
    ap.add_argument("--fs", type=float, default=250.0)
    ap.add_argument("--seconds", type=float, default=5.0)
    ap.add_argument("--vref", type=float, default=4.5)
    ap.add_argument("--gain", type=float, default=24.0)
    ap.add_argument("--bin-file", default="", help="Replay a recorded 49-byte .bin file continuously")
    ap.add_argument("--simulate", action="store_true", help="Stream synthetic 8-channel EEG without hardware")
    args = ap.parse_args()

    if args.simulate:
        stream = _simulated_frames(args.fs)
    elif args.bin_file:
        stream = _bin_file_frames(Path(args.bin_file))
    elif args.port:
        from serial_reader import packets_from_serial

        stream = packets_from_serial(args.port, args.baud)
    else:
        ap.error("Provide a serial port, --bin-file <capture.bin>, or --simulate")

    capacity = max(50, int(round(args.fs * args.seconds)))
    buffers = [deque([0.0] * capacity, maxlen=capacity) for _ in range(8)]

    fig, ax = plt.subplots(figsize=(11, 6))
    x = np.arange(capacity) / args.fs - args.seconds
    lines = [
        ax.plot(x, np.zeros(capacity), color=OKABE_ITO[i], lw=1.2, label=f"CH{i + 1}")[0]
        for i in range(8)
    ]
    ax.set_xlabel("Time (s)")
    ax.set_ylabel("Channel (DC-centered µV)")
    ax.set_title("ADS1299-Core Live EEG Viewer (Engineering Display)")
    ax.grid(True, alpha=0.25)

    def update(_frame_idx: int):
        batch = max(1, int(args.fs / 20))
        for _ in range(batch):
            try:
                frame = next(stream)
            except StopIteration:
                break
            uvs = codes_to_uv(frame.channels, vref_volts=args.vref, gain=args.gain)
            for ch, value in enumerate(uvs):
                buffers[ch].append(float(value))
        arr = np.asarray([list(b) for b in buffers], dtype=float)
        centered = arr - np.mean(arr, axis=1, keepdims=True)
        spacing = max(float(np.nanpercentile(np.abs(centered), 95)) * 3.5, 25.0)
        offsets = [ch * spacing for ch in range(8)]
        for ch, line in enumerate(lines):
            line.set_ydata(centered[ch] + offsets[ch])
        ax.set_yticks(offsets)
        ax.set_yticklabels([f"CH{i + 1}" for i in range(8)])
        ax.set_ylim(-spacing, offsets[-1] + spacing)
        return lines

    # Retain reference on `fig` and local scope so Matplotlib >= 3.8 never GC-deletes it
    anim = FuncAnimation(fig, update, interval=50, blit=False, cache_frame_data=False)
    fig._ads1299_anim = anim  # type: ignore[attr-defined]
    plt.tight_layout()
    plt.show()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
