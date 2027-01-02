#!/usr/bin/env python3
"""XR / smart-glasses display refresh rate vs SSVEP stimulus timing validator.

On AR/VR headsets (60, 72, 90, or 120 Hz display panels), naive square-wave
flicker frequencies that do not divide the display refresh rate introduce
inter-frame duty-cycle jitter and spurious subharmonics, degrading ADS1299
CCA/FBCCA/TRCA classification accuracy. This zero-dependency utility audits
candidate SSVEP target frequencies against a given XR panel refresh rate and
recommends sampled sinusoidal modulation (Manyakov et al., 2013; Chen et al., 2015).
"""

from __future__ import annotations

import argparse


def audit_ssvep_targets(refresh_hz: float, targets_hz: list[float]) -> list[dict[str, object]]:
    if refresh_hz <= 0:
        raise ValueError("refresh_hz must be positive")
    rows: list[dict[str, object]] = []
    for f_stim in targets_hz:
        frames_per_cycle = refresh_hz / f_stim
        nearest_int = max(2, round(frames_per_cycle))
        exact_div_freq = refresh_hz / nearest_int
        square_freq_err_hz = abs(exact_div_freq - f_stim)
        nyquist_ok = f_stim <= 0.4 * refresh_hz
        mode = (
            "integer_square_or_sine"
            if square_freq_err_hz < 1e-6 and nyquist_ok
            else ("sampled_sinusoid_only" if nyquist_ok else "unsafe_above_panel_nyquist")
        )
        rows.append(
            {
                "target_hz": round(f_stim, 3),
                "frames_per_cycle": round(frames_per_cycle, 3),
                "recommended_modulation": mode,
                "nearest_integer_divider_hz": round(exact_div_freq, 3),
            }
        )
    return rows


def main() -> int:
    ap = argparse.ArgumentParser(description="XR / smart-glasses SSVEP refresh-rate timing auditor")
    ap.add_argument("--refresh-hz", type=float, default=90.0, help="XR display refresh rate in Hz (e.g. 60, 72, 90, 120)")
    ap.add_argument("--targets", default="7.5,9.0,10.0,11.25,12.0,15.0", help="Comma-separated SSVEP frequencies (Hz)")
    args = ap.parse_args()

    targets = [float(tok.strip()) for tok in args.targets.split(",") if tok.strip()]
    rows = audit_ssvep_targets(args.refresh_hz, targets)
    print(f"XR Panel Refresh: {args.refresh_hz:.1f} Hz")
    for r in rows:
        print(
            f"  {r['target_hz']:6.2f} Hz | {r['frames_per_cycle']:6.2f} frames/cycle | "
            f"{r['recommended_modulation']:<26} (int-div={r['nearest_integer_divider_hz']:.2f} Hz)"
        )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
