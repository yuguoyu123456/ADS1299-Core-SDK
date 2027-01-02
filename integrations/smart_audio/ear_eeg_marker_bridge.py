#!/usr/bin/env python3
"""Auditory ERP & Ear-EEG GPIO hardware trigger alignment checker.

Compares host audio onset timestamps against TI ADS1299 `GPIO[4:1]` rising-edge
markers embedded in the 24-bit status word (`status[2] & 0x0F`), quantifying
mean audio latency offset and trigger jitter in milliseconds (critical for
AEP, ASSR, and auditory P300 paradigms where >5 ms jitter blurs N100/P300 peaks).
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

from packet import Frame, decode_status_word  # noqa: E402


def extract_gpio_rising_edges_us(frames: list[Frame], bit_mask: int = 0x01) -> list[int]:
    edges_us: list[int] = []
    prev_high = False
    for fr in frames:
        st = decode_status_word(fr.status)
        high = bool(st.gpio & bit_mask)
        if high and not prev_high:
            edges_us.append(fr.timestamp_us)
        prev_high = high
    return edges_us


def summarize_trigger_jitter_ms(expected_us: list[int], observed_us: list[int]) -> dict[str, float]:
    n = min(len(expected_us), len(observed_us))
    if n == 0:
        raise ValueError("No aligned trigger pairs available")
    diffs_ms = [(observed_us[i] - expected_us[i]) / 1000.0 for i in range(n)]
    mean_ms = sum(diffs_ms) / n
    var_ms = sum((d - mean_ms) ** 2 for d in diffs_ms) / max(1, n - 1)
    return {
        "matched_triggers": float(n),
        "mean_offset_ms": mean_ms,
        "jitter_sd_ms": math.sqrt(var_ms),
        "max_abs_error_ms": max(abs(d - mean_ms) for d in diffs_ms),
    }


def main() -> int:
    ap = argparse.ArgumentParser(description="Ear-EEG / smart-audio GPIO trigger jitter analyzer")
    ap.add_argument("--self-test", action="store_true", help="Run synthetic 250 SPS auditory trigger check")
    args = ap.parse_args()

    frames: list[Frame] = []
    expected_onsets_us = [200_000, 700_000, 1_200_000, 1_700_000]
    onset_set = set(expected_onsets_us)
    for seq in range(500):
        ts_us = seq * 4000  # 250 SPS (4.0 ms period)
        gpio = 0x01 if any(0 <= (ts_us - o) < 20_000 for o in onset_set) else 0x00
        status = bytes([0xC0, 0x00, gpio])
        frames.append(Frame(0, 0, seq, ts_us, status, (0,) * 8))

    edges = extract_gpio_rising_edges_us(frames)
    report = summarize_trigger_jitter_ms(expected_onsets_us, edges)
    if args.self_test:
        assert int(report["matched_triggers"]) == 4
        assert report["jitter_sd_ms"] < 0.01
    print(
        f"Ear-EEG GPIO triggers matched={int(report['matched_triggers'])} | "
        f"offset={report['mean_offset_ms']:.3f} ms | jitter_sd={report['jitter_sd_ms']:.3f} ms"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
