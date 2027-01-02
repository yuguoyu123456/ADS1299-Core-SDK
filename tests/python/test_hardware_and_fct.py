#!/usr/bin/env python3
"""Regression tests for hardware specs, multi-chip SPI/noise calculator,
open-hardware release schema, and automated FCT bench acceptance runner.
"""

from __future__ import annotations

import csv
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "hardware" / "multi_ads1299"))
sys.path.insert(0, str(ROOT / "pc_tools" / "python"))

from fct_bench_runner import run_self_test  # noqa: E402
from spi_timing_and_noise_calculator import compute_hardware_budget  # noqa: E402


def test_pinout_and_bom_files() -> None:
    pinout = json.loads(
        (ROOT / "hardware" / "ads1299_core_module" / "pinout_and_rails.json").read_text(encoding="utf-8")
    )
    assert pinout["spi_contract"]["mode"] == 1
    assert pinout["spi_contract"]["cpol"] == 0
    assert pinout["spi_contract"]["cpha"] == 1
    pins = pinout["host_header_2x10_pinout"]
    assert len(pins) == 20
    assert [p["pin"] for p in pins] == list(range(1, 21))

    with (ROOT / "hardware" / "ads1299_core_module" / "bom_core_module.csv").open(encoding="utf-8") as fp:
        rows = list(csv.DictReader(fp))
    assert len(rows) >= 14
    refs = {r["ref_des"] for r in rows}
    assert "U1" in refs and "C_VCAP1A" in refs and "R_PROT1..18" in refs

    schema = json.loads(
        (ROOT / "pcb_products" / "templates" / "hardware_release.schema.json").read_text(encoding="utf-8")
    )
    assert schema["properties"]["research_use_only"]["const"] is True


def test_spi_and_noise_calculator() -> None:
    b8 = compute_hardware_budget(num_devices=1, sample_rate_sps=250, vref_volts=4.5, pga_gain=24.0)
    assert b8.total_channels == 8
    assert b8.bytes_per_sample_sweep == 27
    assert abs(b8.lsb_nanovolts - 22.3517) < 0.001
    assert b8.recommended_sclk_hz >= 1_000_000
    assert 3000.0 < b8.rc_diff_cutoff_hz < 3500.0

    b64 = compute_hardware_budget(num_devices=8, sample_rate_sps=1000, vref_volts=4.5, pga_gain=24.0)
    assert b64.total_channels == 64
    assert b64.bytes_per_sample_sweep == 216
    assert b64.min_sclk_hz > b8.min_sclk_hz


def test_fct_runner() -> None:
    assert run_self_test() == 0


def main() -> int:
    for fn in (test_pinout_and_bom_files, test_spi_and_noise_calculator, test_fct_runner):
        fn()
        print(f"PASS {fn.__name__}")
    print("Hardware specs, SPI/noise calculator & FCT bench tests passed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
