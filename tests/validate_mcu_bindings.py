#!/usr/bin/env python3
"""Host-compile and execute contract tests and progressive examples across all
binding-enabled MCU targets in firmware/mcu/.

Uses gcc -std=c11 -Wall -Wextra -Werror in parallel so regressions in board
config contracts, fail-closed bindings, or progressive core-driver examples
are caught immediately without requiring vendor toolchains.
"""

from __future__ import annotations

import concurrent.futures
import os
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MCU_ROOT = ROOT / "firmware" / "mcu"
CORE_DIR = ROOT / "firmware" / "core_driver" / "ads1299"
CORE_SRCS = [
    str(p)
    for p in sorted(CORE_DIR.glob("*.c"))
    if not p.name.endswith("selftest.c")
]


def discover_targets() -> list[Path]:
    targets = []
    for vendor in sorted(MCU_ROOT.iterdir()):
        if not vendor.is_dir() or vendor.name.startswith("_"):
            continue
        for mcu in sorted(vendor.iterdir()):
            if not mcu.is_dir():
                continue
            if (mcu / "board" / "board_ads1299_binding.c").is_file() and (
                mcu / "tests" / "test_board_binding.c"
            ).is_file():
                targets.append(mcu)
    return targets


def verify_target(mcu_dir: Path, tmp_root: Path) -> tuple[str, int, int, list[str]]:
    rel = str(mcu_dir.relative_to(MCU_ROOT))
    port_dir = mcu_dir / "ads1299_port"
    board_dir = mcu_dir / "board"
    port_srcs = [
        str(port_dir / "ads1299_spi.c"),
        str(port_dir / "ads1299_gpio.c"),
        str(port_dir / "ads1299_drdy.c"),
    ]
    bind_c = str(board_dir / "board_ads1299_binding.c")
    incs = ["-I", str(CORE_DIR), "-I", str(port_dir), "-I", str(board_dir)]
    out_dir = tmp_root / rel.replace("/", "_")
    out_dir.mkdir(parents=True, exist_ok=True)

    errors: list[str] = []
    tests_ok = 0
    examples_ok = 0

    for tf in ("test_port_validation.c", "test_board_config.c", "test_board_binding.c"):
        tp = mcu_dir / "tests" / tf
        if not tp.is_file():
            errors.append(f"{rel}: missing tests/{tf}")
            continue
        exe = out_dir / tf.replace(".c", "")
        srcs = [str(tp)] + port_srcs + ([bind_c] if tf == "test_board_binding.c" else [])
        r = subprocess.run(
            ["gcc", "-std=c11", "-Wall", "-Wextra", "-Werror"] + incs + srcs + ["-o", str(exe)],
            capture_output=True,
            text=True,
        )
        if r.returncode != 0:
            errors.append(f"{rel}/tests/{tf} compile failed:\n{r.stderr.strip()}")
            continue
        rr = subprocess.run([str(exe)], capture_output=True, text=True)
        if rr.returncode != 0:
            errors.append(f"{rel}/tests/{tf} failed (rc={rr.returncode}):\n{rr.stderr.strip()}")
            continue
        tests_ok += 1

    for ef in ("probe_id.c", "internal_test.c", "input_short.c", "eeg_250sps.c", "stream_bounded.c"):
        ep = mcu_dir / "examples" / ef
        if not ep.is_file():
            errors.append(f"{rel}: missing examples/{ef}")
            continue
        exe = out_dir / ef.replace(".c", "")
        srcs = [str(ep), bind_c] + port_srcs + CORE_SRCS
        r = subprocess.run(
            ["gcc", "-std=c11", "-Wall", "-Wextra", "-Werror"] + incs + srcs + ["-o", str(exe)],
            capture_output=True,
            text=True,
        )
        if r.returncode != 0:
            errors.append(f"{rel}/examples/{ef} compile failed:\n{r.stderr.strip()}")
            continue
        examples_ok += 1

    return rel, tests_ok, examples_ok, errors


def main() -> int:
    targets = discover_targets()
    assert targets, "No binding-enabled MCU targets found"

    total_tests = 0
    total_examples = 0
    all_errors: list[str] = []

    with tempfile.TemporaryDirectory(prefix="ads1299_mcu_check_") as td:
        tmp_root = Path(td)
        max_workers = min(16, (os.cpu_count() or 4) * 2)
        with concurrent.futures.ThreadPoolExecutor(max_workers=max_workers) as pool:
            futs = [pool.submit(verify_target, m, tmp_root) for m in targets]
            for fut in concurrent.futures.as_completed(futs):
                _, t_ok, e_ok, errs = fut.result()
                total_tests += t_ok
                total_examples += e_ok
                all_errors.extend(errs)

    if all_errors:
        for e in all_errors[:20]:
            print("ERROR:", e)
        print(f"FAILED: {len(all_errors)} error(s) across {len(targets)} MCU targets")
        return 1

    print(
        f"MCU binding validation OK: {len(targets)} targets, "
        f"{total_tests} host tests executed & passed, "
        f"{total_examples} progressive examples compiled cleanly (-Wall -Wextra -Werror)"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
