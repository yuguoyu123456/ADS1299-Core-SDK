#!/usr/bin/env python3
"""Regression tests for brain_regions/ Brodmann BA1-52, 10-10 electrodes,
ADS1299 8..64CH montages, SVG topomap generator, and C11 preset parity.
"""

from __future__ import annotations

import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "brain_regions"))

from brain_atlas import (  # noqa: E402
    get_brodmann_area,
    get_electrode_info,
    get_montage,
    load_ads1299_montages,
    load_brodmann_atlas,
    load_cortex_mappings,
    load_electrode_catalog,
    normalize_electrode_label,
    render_montage_svg,
)


def test_brodmann_1_to_52_complete() -> None:
    atlas = load_brodmann_atlas()
    areas = atlas["areas"]
    assert len(areas) == 52
    numbers = [a["ba"] for a in areas]
    assert numbers == list(range(1, 53))
    tiers = set(atlas["observability_tiers"])
    for n in range(1, 53):
        info = get_brodmann_area(n)
        assert info["code"] == f"BA{n:02d}"
        assert info["eeg_observability"] in tiers
        for elec in info["approx_10_10_projection"]:
            assert normalize_electrode_label(elec) == elec


def test_electrodes_and_legacy_aliases() -> None:
    cat = load_electrode_catalog()
    labels = [e["label"] for e in cat["electrodes"]]
    assert len(labels) == len(set(labels)), "Duplicate electrode labels"
    assert normalize_electrode_label("T3") == "T7"
    assert normalize_electrode_label("T4") == "T8"
    assert normalize_electrode_label("T5") == "P7"
    assert normalize_electrode_label("T6") == "P8"
    assert normalize_electrode_label("fp1") == "Fp1"
    assert normalize_electrode_label("poz") == "POz"

    c3 = get_electrode_info("C3")
    assert c3["hemisphere"] == "left"
    assert c3["cortex_projection"] is not None
    assert 4 in c3["cortex_projection"]["approx_ba"]


def test_ads1299_montages_and_svg() -> None:
    montages = load_ads1299_montages()["montages"]
    expected_counts = {
        "general_8ch": (1, 8),
        "ssvep_8ch": (1, 8),
        "motor_imagery_8ch": (1, 8),
        "p300_8ch": (1, 8),
        "ear_eeg_8ch": (1, 8),
        "research_16ch": (2, 16),
        "dense_32ch": (4, 32),
        "full_64ch": (8, 64),
    }
    for key, (devs, chs) in expected_counts.items():
        m = get_montage(key)
        assert m["ads1299_devices"] == devs
        assert m["channel_count"] == chs
        assert len(m["channel_map"]) == chs
        assert len({c["electrode"] for c in m["channel_map"]}) == chs
        svg = render_montage_svg(key)
        assert svg.startswith("<svg ") and svg.strip().endswith("</svg>")

    mappings = load_cortex_mappings()["mappings"]
    assert len(mappings) >= 30


def test_c11_montage_header_parity() -> None:
    c_src = r"""
    #include <assert.h>
    #include <string.h>
    #include "ads1299_montage_presets.h"
    int main(void) {
        const ads1299_montage_descriptor_t *m8 = ads1299_get_montage_preset(ADS1299_MONTAGE_SSVEP_8CH);
        assert(m8 != NULL && m8->channel_count == 8u && m8->ads1299_devices == 1u);
        assert(strcmp(ads1299_montage_channel_label(ADS1299_MONTAGE_SSVEP_8CH, 6u), "Oz") == 0);
        const ads1299_montage_descriptor_t *m64 = ads1299_get_montage_preset(ADS1299_MONTAGE_FULL_64CH);
        assert(m64 != NULL && m64->channel_count == 64u && m64->ads1299_devices == 8u);
        assert(strcmp(ads1299_montage_channel_label(ADS1299_MONTAGE_FULL_64CH, 0u), "Fp1") == 0);
        assert(strcmp(ads1299_montage_channel_label(ADS1299_MONTAGE_FULL_64CH, 63u), "O2") == 0);
        assert(ads1299_montage_channel_label(ADS1299_MONTAGE_FULL_64CH, 64u) == NULL);
        return 0;
    }
    """
    with tempfile.TemporaryDirectory() as td:
        src = Path(td) / "t.c"
        exe = Path(td) / "t"
        src.write_text(c_src, encoding="utf-8")
        subprocess.run(
            ["gcc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-I", str(ROOT / "brain_regions"), str(src), "-o", str(exe)],
            check=True,
        )
        subprocess.run([str(exe)], check=True)


def main() -> int:
    for fn in (
        test_brodmann_1_to_52_complete,
        test_electrodes_and_legacy_aliases,
        test_ads1299_montages_and_svg,
        test_c11_montage_header_parity,
    ):
        fn()
        print(f"PASS {fn.__name__}")
    print("Brain regions & ADS1299 montage atlas tests passed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
