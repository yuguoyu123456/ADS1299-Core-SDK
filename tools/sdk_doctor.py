#!/usr/bin/env python3
"""One-command ADS1299-Core-SDK healthcheck & toolchain doctor (`tools/sdk_doctor.py`).

Checks local compilers/simulators (`gcc`, `python3`, `iverilog`, `node`), counts
all hardware targets (210 MCUs, 25 FPGAs, 8 Linux SBCs), verifies JSON manifests,
and optionally runs fast C11 + Python smoke gates (`--quick`).
"""

from __future__ import annotations

import argparse
import json
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]


def _check_tool(binary: str) -> str:
    path = shutil.which(binary)
    return path if path else "MISSING"


def main() -> int:
    ap = argparse.ArgumentParser(description="ADS1299-Core-SDK repository & toolchain doctor")
    ap.add_argument("--quick", action="store_true", help="Run fast catalog, C11 DSP/packet, and Python smoke checks")
    args = ap.parse_args()

    mcu_projects = sorted((ROOT / "firmware" / "mcu").glob("*/*/project.json"))
    fpga_projects = sorted((ROOT / "firmware" / "fpga").glob("*/*/project.json"))
    linux_Makefiles = sorted((ROOT / "firmware" / "linux_compute").glob("*/*/Makefile"))

    print("=== ADS1299-Core-SDK Doctor ===")
    print(f"  Workspace    : {ROOT}")
    print(f"  MCU/RISC-V   : {len(mcu_projects)} targets")
    print(f"  FPGA Verilog : {len(fpga_projects)} targets")
    print(f"  Linux SBCs   : {len(linux_Makefiles)} targets")
    for tool in ("gcc", "python3", "iverilog", "vvp", "node"):
        print(f"  Tool [{tool:<8}]: {_check_tool(tool)}")

    # Verify all JSON files parse cleanly
    bad_json = []
    for jf in sorted(ROOT.rglob("*.json")):
        if ".git" in jf.parts:
            continue
        try:
            json.loads(jf.read_text(encoding="utf-8"))
        except Exception as exc:
            bad_json.append(f"{jf}: {exc}")
    if bad_json:
        for msg in bad_json:
            print("JSON ERROR:", msg, file=sys.stderr)
        return 1
    print("  JSON Schemas : PASS")

    if len(mcu_projects) != 210 or len(fpga_projects) != 25 or len(linux_Makefiles) != 8:
        print("ERROR: Unexpected hardware target counts", file=sys.stderr)
        return 1

    if args.quick:
        cmds = [
            [sys.executable, str(ROOT / "tests" / "validate_mcu_catalog.py")],
            [sys.executable, str(ROOT / "tests" / "validate_fpga_ecosystem.py")],
            [sys.executable, str(ROOT / "tests" / "validate_transport_layer.py")],
            [sys.executable, str(ROOT / "tests" / "python" / "test_brain_regions.py")],
            [sys.executable, str(ROOT / "tests" / "python" / "test_hardware_and_fct.py")],
            [sys.executable, str(ROOT / "tests" / "python" / "test_packet.py")],
        ]
        for cmd in cmds:
            res = subprocess.run(cmd, cwd=str(ROOT))
            if res.returncode != 0:
                return res.returncode
        print("  Quick Smoke  : PASS")

    print("SDK Doctor Result: HEALTHY")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
