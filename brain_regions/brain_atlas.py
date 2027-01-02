#!/usr/bin/env python3
"""Evidence-graded Neuroanatomy & ADS1299 Electrode Montage Atlas Engine.

Zero third-party dependencies (standard library only). Connects physical
ADS1299-Core channels (CH1..CH64) -> ACNS-2016 10-20 / 10-10 scalp electrodes
-> approximate cortical projections -> Brodmann areas (BA1-BA52) -> SVG 2D
head topomaps.
"""

from __future__ import annotations

import argparse
import html
import json
from pathlib import Path
from typing import Any

ATLAS_ROOT = Path(__file__).resolve().parent
BRODMANN_PATH = ATLAS_ROOT / "brodmann_areas" / "brodmann_areas.json"
ELECTRODES_PATH = ATLAS_ROOT / "eeg_electrode_systems" / "electrodes_10_10.json"
MONTAGES_PATH = ATLAS_ROOT / "eeg_electrode_systems" / "ads1299_montages.json"
MAPPING_PATH = ATLAS_ROOT / "electrode_cortex_mapping" / "electrode_cortex_mapping.json"

# Colorblind-safe Okabe-Ito scientific palette
OKABE_ITO = (
    "#0072B2",
    "#D55E00",
    "#009E73",
    "#CC79A7",
    "#E69F00",
    "#56B4E9",
    "#F0E442",
    "#332288",
)


def load_brodmann_atlas() -> dict[str, Any]:
    return json.loads(BRODMANN_PATH.read_text(encoding="utf-8"))


def load_electrode_catalog() -> dict[str, Any]:
    return json.loads(ELECTRODES_PATH.read_text(encoding="utf-8"))


def load_ads1299_montages() -> dict[str, Any]:
    return json.loads(MONTAGES_PATH.read_text(encoding="utf-8"))


def load_cortex_mappings() -> dict[str, Any]:
    return json.loads(MAPPING_PATH.read_text(encoding="utf-8"))


def normalize_electrode_label(label: str) -> str:
    """Normalize legacy 10-20 labels (T3/T4/T5/T6) and casing to ACNS-2016."""
    cleaned = label.strip()
    catalog = load_electrode_catalog()
    aliases: dict[str, str] = catalog["legacy_aliases"]
    if cleaned in aliases:
        return aliases[cleaned]
    upper = cleaned.upper()
    if upper in aliases:
        return aliases[upper]
    by_lower = {e["label"].lower(): e["label"] for e in catalog["electrodes"]}
    if cleaned.lower() in by_lower:
        return by_lower[cleaned.lower()]
    raise KeyError(f"Unknown 10-20 / 10-10 electrode label: {label!r}")


def get_electrode_info(label: str) -> dict[str, Any]:
    canonical = normalize_electrode_label(label)
    catalog = load_electrode_catalog()
    electrode = next(e for e in catalog["electrodes"] if e["label"] == canonical)
    mappings = {m["electrode"]: m for m in load_cortex_mappings()["mappings"]}
    result = dict(electrode)
    result["cortex_projection"] = mappings.get(canonical)
    return result


def get_brodmann_area(ba_number: int) -> dict[str, Any]:
    if not 1 <= int(ba_number) <= 52:
        raise ValueError(f"Brodmann area must be in 1..52, got {ba_number!r}")
    atlas = load_brodmann_atlas()
    for area in atlas["areas"]:
        if area["ba"] == int(ba_number):
            return dict(area)
    raise KeyError(f"BA{ba_number:02d} not found")


def get_montage(preset_id: str) -> dict[str, Any]:
    montages = load_ads1299_montages()["montages"]
    if preset_id not in montages:
        valid = ", ".join(sorted(montages))
        raise KeyError(f"Unknown montage preset {preset_id!r}; available: {valid}")
    preset = dict(montages[preset_id])
    channels = []
    for idx, label in enumerate(preset["channels"], start=1):
        dev_idx = (idx - 1) // 8 + 1
        ch_in_dev = (idx - 1) % 8 + 1
        info = get_electrode_info(label)
        channels.append(
            {
                "global_channel": idx,
                "ads1299_device": dev_idx,
                "ads1299_pin": f"IN{ch_in_dev}P/IN{ch_in_dev}N",
                "electrode": info["label"],
                "region": info["region"],
                "hemisphere": info["hemisphere"],
                "x": info["x"],
                "y": info["y"],
                "cortex_projection": info["cortex_projection"],
            }
        )
    preset["channel_map"] = channels
    return preset


def render_montage_svg(preset_id: str, width: int = 560, height: int = 580) -> str:
    """Render a publication-clean 2D scalp topomap SVG for any ADS1299 montage."""
    preset = get_montage(preset_id)
    catalog = load_electrode_catalog()["electrodes"]
    active = {item["electrode"]: item for item in preset["channel_map"]}

    cx = width / 2.0
    cy = height / 2.0 + 10.0
    radius = min(width, height) * 0.37

    parts = [
        f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {width} {height}" '
        f'width="{width}" height="{height}" role="img" '
        f'aria-label="{html.escape(preset["name"])}">',
        "<style>",
        "  .bg { fill: #0f172a; }",
        "  .head { fill: #1e293b; stroke: #94a3b8; stroke-width: 2.5; }",
        "  .grid { fill: none; stroke: #334155; stroke-width: 1; stroke-dasharray: 4 4; }",
        "  .passive { fill: #334155; stroke: #475569; stroke-width: 1; }",
        "  .passive-txt { fill: #64748b; font: 9px ui-monospace, SFMono-Regular, monospace; text-anchor: middle; }",
        "  .active-txt { fill: #ffffff; font: bold 10px system-ui, -apple-system, sans-serif; text-anchor: middle; }",
        "  .title { fill: #f8fafc; font: bold 15px system-ui, -apple-system, sans-serif; text-anchor: middle; }",
        "  .sub { fill: #94a3b8; font: 11px system-ui, -apple-system, sans-serif; text-anchor: middle; }",
        "</style>",
        f'<rect class="bg" x="0" y="0" width="{width}" height="{height}" rx="14"/>',
        f'<text class="title" x="{cx:.1f}" y="28">{html.escape(preset["name"])}</text>',
        f'<text class="sub" x="{cx:.1f}" y="46">{preset["ads1299_devices"]}x ADS1299 ({preset["channel_count"]} CH) · {html.escape(preset["reference"])}</text>',
        # Ears and nose landmark
        f'<ellipse class="head" cx="{cx - radius - 8:.1f}" cy="{cy:.1f}" rx="8" ry="24"/>',
        f'<ellipse class="head" cx="{cx + radius + 8:.1f}" cy="{cy:.1f}" rx="8" ry="24"/>',
        f'<polygon class="head" points="{cx - 16:.1f},{cy - radius + 3:.1f} {cx:.1f},{cy - radius - 22:.1f} {cx + 16:.1f},{cy - radius + 3:.1f}"/>',
        f'<circle class="head" cx="{cx:.1f}" cy="{cy:.1f}" r="{radius:.1f}"/>',
        f'<circle class="grid" cx="{cx:.1f}" cy="{cy:.1f}" r="{radius * 0.5:.1f}"/>',
        f'<line class="grid" x1="{cx - radius:.1f}" y1="{cy:.1f}" x2="{cx + radius:.1f}" y2="{cy:.1f}"/>',
        f'<line class="grid" x1="{cx:.1f}" y1="{cy - radius:.1f}" x2="{cx:.1f}" y2="{cy + radius:.1f}"/>',
    ]

    # Draw inactive background 10-10 landmarks lightly
    for elec in catalog:
        label = elec["label"]
        if label in active or label in ("A1", "A2", "Iz"):
            continue
        px = cx + elec["x"] * radius * 0.90
        py = cy - elec["y"] * radius * 0.90
        parts.append(f'<circle class="passive" cx="{px:.1f}" cy="{py:.1f}" r="4"/>')
        parts.append(f'<text class="passive-txt" x="{px:.1f}" y="{py - 6:.1f}">{html.escape(label)}</text>')

    # Draw active ADS1299 channels with device color coding
    for item in preset["channel_map"]:
        px = cx + item["x"] * radius * 0.90
        py = cy - item["y"] * radius * 0.90
        color = OKABE_ITO[(item["ads1299_device"] - 1) % len(OKABE_ITO)]
        r_node = 14 if preset["channel_count"] <= 16 else (11 if preset["channel_count"] <= 32 else 9)
        parts.append(
            f'<circle cx="{px:.1f}" cy="{py:.1f}" r="{r_node}" fill="{color}" stroke="#f8fafc" stroke-width="1.6"/>'
        )
        parts.append(
            f'<text class="active-txt" x="{px:.1f}" y="{py + 3.5:.1f}">{html.escape(item["electrode"])}</text>'
        )

    parts.append(
        f'<text class="sub" x="{cx:.1f}" y="{height - 14}">Approximate scalp projection only (ACNS-2016 10-10; not 1-to-1 Brodmann localization)</text>'
    )
    parts.append("</svg>\n")
    return "\n".join(parts)


def main() -> int:
    ap = argparse.ArgumentParser(description="ADS1299 Neuroanatomy & Scalp Montage Atlas CLI")
    ap.add_argument("--montage", default="", help="Inspect an ADS1299 montage preset (e.g. ssvep_8ch, motor_imagery_8ch, full_64ch)")
    ap.add_argument("--electrode", default="", help="Query a 10-20 / 10-10 electrode (supports legacy T3/T4/T5/T6)")
    ap.add_argument("--ba", type=int, default=0, help="Query Brodmann Area 1..52")
    ap.add_argument("--svg", default="", help="Write 2D head topomap SVG for --montage to path")
    ap.add_argument("--list-montages", action="store_true", help="List all standardized ADS1299 montage presets")
    args = ap.parse_args()

    if args.list_montages:
        for key, val in load_ads1299_montages()["montages"].items():
            print(f"{key:18s} | {val['channel_count']:2d} CH ({val['ads1299_devices']}x ADS1299) | {val['name']}")
        return 0

    if args.ba:
        area = get_brodmann_area(args.ba)
        print(json.dumps(area, indent=2))
        return 0

    if args.electrode:
        info = get_electrode_info(args.electrode)
        print(json.dumps(info, indent=2))
        return 0

    preset_id = args.montage or "general_8ch"
    preset = get_montage(preset_id)
    if args.svg:
        svg_path = Path(args.svg)
        svg_path.parent.mkdir(parents=True, exist_ok=True)
        svg_path.write_text(render_montage_svg(preset_id), encoding="utf-8")
        print(f"Wrote montage topomap SVG: {svg_path}")
    else:
        print(f"{preset['name']} ({preset['channel_count']} channels, {preset['ads1299_devices']}x ADS1299)")
        print(f"Reference: {preset['reference']} | BIAS: {preset['bias']}")
        for ch in preset["channel_map"]:
            proj = ch["cortex_projection"]
            ba_str = f"approx BA{proj['approx_ba']}" if proj else "scalp coordinate"
            print(
                f"  CH{ch['global_channel']:02d} (Dev#{ch['ads1299_device']} {ch['ads1299_pin']}) -> "
                f"{ch['electrode']:4s} [{ch['region']}] ({ba_str})"
            )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
