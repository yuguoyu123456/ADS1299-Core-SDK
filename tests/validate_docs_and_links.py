#!/usr/bin/env python3
"""Repository-wide Markdown relative link, JSON schema, PWA asset, and catalog parity validator."""

from __future__ import annotations

import json
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
LINK_RE = re.compile(r"!?\[[^\]]*\]\(([^)]+)\)")
CODE_BLOCK_RE = re.compile(r"```.*?```", re.DOTALL)


def main() -> int:
    errors: list[str] = []

    # 1. Verify all JSON and webmanifest files parse cleanly
    for pattern in ("*.json", "*.webmanifest"):
        for jf in sorted(ROOT.rglob(pattern)):
            if ".git" in jf.parts:
                continue
            try:
                json.loads(jf.read_text(encoding="utf-8"))
            except Exception as exc:
                errors.append(f"Invalid JSON {jf.relative_to(ROOT)}: {exc}")

    # 2. Verify PWA manifest icons exist
    manifest_path = ROOT / "integrations" / "mobile" / "web_pwa" / "manifest.webmanifest"
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    for icon in manifest.get("icons", []):
        icon_file = (manifest_path.parent / icon["src"]).resolve()
        if not icon_file.exists():
            errors.append(f"Missing PWA icon referenced in manifest: {icon['src']}")

    # 3. Verify hardware target counts match documented totals (210 MCUs, 25 FPGAs, 8 Linux SBCs)
    mcu_count = len(list((ROOT / "firmware" / "mcu").glob("*/*/project.json")))
    fpga_count = len(list((ROOT / "firmware" / "fpga").glob("*/*/project.json")))
    linux_count = len(list((ROOT / "firmware" / "linux_compute").glob("*/*/Makefile")))
    if (mcu_count, fpga_count, linux_count) != (210, 25, 8):
        errors.append(f"Unexpected target counts: MCU={mcu_count}, FPGA={fpga_count}, Linux={linux_count}")

    # 4. Verify all relative links across every Markdown file in the repository
    md_files = [p for p in sorted(ROOT.rglob("*.md")) if ".git" not in p.parts]
    for md in md_files:
        text = CODE_BLOCK_RE.sub("", md.read_text(encoding="utf-8"))
        for raw_target in LINK_RE.findall(text):
            target = raw_target.strip().split()[0]  # strip optional title
            if (
                not target
                or target.startswith(("#", "http://", "https://", "mailto:", "conversation://", "file://"))
                or "<" in target
                or "*" in target
            ):
                continue
            rel_path = target.split("#", 1)[0].split("?", 1)[0]
            if not rel_path:
                continue
            resolved = (md.parent / rel_path).resolve()
            if not resolved.exists():
                errors.append(f"Broken link in {md.relative_to(ROOT)} -> {raw_target}")

    if errors:
        for err in errors[:50]:
            print("ERROR:", err, file=sys.stderr)
        print(f"FAILED validate_docs_and_links.py ({len(errors)} issues)", file=sys.stderr)
        return 1

    print(
        f"Docs, JSON, PWA & link integrity verified: {len(md_files)} Markdown files, "
        f"{mcu_count} MCUs, {fpga_count} FPGAs, {linux_count} Linux SBCs — 0 broken links."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
