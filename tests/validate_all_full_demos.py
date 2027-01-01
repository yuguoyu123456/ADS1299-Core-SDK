#!/usr/bin/env python3
"""Compile and execute EVERY end-to-end chip demo across firmware/:
  - All 210 MCU full demos (gcc -std=c11 -Wall -Wextra -Werror -DADS1299_DEMO_HOST_SIMULATION)
  - All 25 FPGA top-level demos + testbenches (iverilog + vvp)
  - All 6 Rockchip Linux CLI demos (--simulate --mode full --out --csv)
"""

from __future__ import annotations

import concurrent.futures
import os
import shutil
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MCU_ROOT = ROOT / "firmware" / "mcu"
FPGA_ROOT = ROOT / "firmware" / "fpga"
LINUX_RK = ROOT / "firmware" / "linux_compute" / "Rockchip"
CORE_DIR = ROOT / "firmware" / "core_driver" / "ads1299"
PKT_DIR = ROOT / "firmware" / "common" / "data_packet"
TR_DIR = ROOT / "firmware" / "transport"

SHARED_SRCS = (
    [str(p) for p in sorted(CORE_DIR.glob("*.c")) if not p.name.endswith("selftest.c")]
    + [str(p) for p in sorted(PKT_DIR.glob("*.c")) if not p.name.endswith("selftest.c")]
    + [str(TR_DIR / "ads1299_transport.c")]
)
SHARED_INCS = ["-I", str(CORE_DIR), "-I", str(PKT_DIR), "-I", str(TR_DIR)]


def test_mcu_demo(mcu_dir: Path, tmp_root: Path) -> tuple[str, str | None]:
    rel = str(mcu_dir.relative_to(MCU_ROOT))
    demos = sorted((mcu_dir / "examples").glob("*_full_demo.c"))
    if not demos:
        return rel, f"{rel}: missing *_full_demo.c"
    demo = demos[0]
    port_dir = mcu_dir / "ads1299_port"
    port_srcs = [
        str(port_dir / "ads1299_spi.c"),
        str(port_dir / "ads1299_gpio.c"),
        str(port_dir / "ads1299_drdy.c"),
    ]
    exe = tmp_root / ("mcu_" + rel.replace("/", "_"))
    cmd = (
        ["gcc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-DADS1299_DEMO_HOST_SIMULATION"]
        + SHARED_INCS
        + ["-I", str(port_dir), str(demo)]
        + port_srcs
        + SHARED_SRCS
        + ["-lm", "-o", str(exe)]
    )
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        return rel, f"COMPILE FAIL {rel}:\n{r.stderr.strip()}"
    rr = subprocess.run([str(exe)], capture_output=True, text=True)
    if rr.returncode != 0 or "full demo PASS:" not in rr.stdout:
        return rel, f"RUN FAIL {rel} (rc={rr.returncode}): {rr.stdout} {rr.stderr}"
    return rel, None


def test_fpga_demo(pkg_dir: Path, tmp_root: Path) -> tuple[str, str | None]:
    rel = str(pkg_dir.relative_to(FPGA_ROOT))
    sim_out = tmp_root / ("fpga_" + rel.replace("/", "_") + ".vvp")
    files = [
        str(pkg_dir / "rtl" / "ads1299_spi_master.v"),
        str(pkg_dir / "rtl" / "ads1299_controller.v"),
        str(pkg_dir / "rtl" / "frame_parser.v"),
        str(pkg_dir / "examples" / "ads1299_fpga_demo_top.v"),
        str(pkg_dir / "examples" / "ads1299_fpga_demo_tb.v"),
    ]
    r = subprocess.run(["iverilog", "-g2005", "-o", str(sim_out)] + files, capture_output=True, text=True)
    if r.returncode != 0:
        return rel, f"IVERILOG FAIL {rel}:\n{r.stderr.strip()}"
    rr = subprocess.run(["vvp", str(sim_out)], capture_output=True, text=True, timeout=30)
    if rr.returncode != 0 or "PASS:" not in rr.stdout:
        return rel, f"VVP FAIL {rel}:\n{rr.stdout}\n{rr.stderr}"
    return rel, None


def test_linux_demo(soc_dir: Path, tmp_root: Path) -> tuple[str, str | None]:
    soc = soc_dir.name
    exe = tmp_root / f"linux_{soc}"
    out_bin = tmp_root / f"{soc}.bin"
    out_csv = tmp_root / f"{soc}.csv"
    cmd = (
        ["gcc", "-std=c11", "-Wall", "-Wextra", "-Werror"]
        + SHARED_INCS
        + [
            "-I", str(soc_dir),
            str(soc_dir / "ads1299_linux_demo.c"),
            str(soc_dir / "ads1299_linux_port.c"),
        ]
        + SHARED_SRCS
        + ["-lm", "-o", str(exe)]
    )
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        return soc, f"COMPILE FAIL {soc}:\n{r.stderr.strip()}"
    rr = subprocess.run(
        [str(exe), "--simulate", "--mode", "full", "--frames", "32",
         "--out", str(out_bin), "--csv", str(out_csv)],
        capture_output=True,
        text=True,
    )
    if rr.returncode != 0 or "EEG stream PASS:" not in rr.stdout:
        return soc, f"RUN FAIL {soc}: {rr.stdout} {rr.stderr}"
    if out_bin.stat().st_size != 32 * 49:
        return soc, f"BAD BIN SIZE {soc}: {out_bin.stat().st_size}"
    if len(out_csv.read_text(encoding="utf-8").splitlines()) != 33:
        return soc, f"BAD CSV LINES {soc}"
    return soc, None


def main() -> int:
    mcus = [
        m
        for v in sorted(MCU_ROOT.iterdir())
        if v.is_dir() and not v.name.startswith("_")
        for m in sorted(v.iterdir())
        if m.is_dir()
    ]
    fpgas = sorted(p.parent for p in FPGA_ROOT.rglob("project.json"))
    linux_socs = [d for d in sorted(LINUX_RK.iterdir()) if d.is_dir()]

    has_iverilog = shutil.which("iverilog") is not None and shutil.which("vvp") is not None
    errors: list[str] = []

    with tempfile.TemporaryDirectory(prefix="ads1299_all_demos_") as td:
        tmp = Path(td)
        max_workers = min(16, (os.cpu_count() or 4) * 2)
        with concurrent.futures.ThreadPoolExecutor(max_workers=max_workers) as pool:
            mcu_futs = [pool.submit(test_mcu_demo, m, tmp) for m in mcus]
            fpga_futs = [pool.submit(test_fpga_demo, f, tmp) for f in fpgas] if has_iverilog else []
            linux_futs = [pool.submit(test_linux_demo, s, tmp) for s in linux_socs]

            for fut in concurrent.futures.as_completed(mcu_futs + fpga_futs + linux_futs):
                _, err = fut.result()
                if err:
                    errors.append(err)

    if errors:
        for e in errors[:15]:
            print("ERROR:", e)
        print(f"FAILED: {len(errors)} demo error(s)")
        return 1

    print(
        f"ALL FULL DEMOS OK: {len(mcus)} MCUs compiled & executed PASS | "
        f"{len(fpgas) if has_iverilog else 0} FPGAs Verilog simulated PASS | "
        f"{len(linux_socs)} Rockchip Linux CLI demos executed & verified PASS"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
