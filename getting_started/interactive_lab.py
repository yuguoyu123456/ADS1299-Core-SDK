#!/usr/bin/env python3
"""Zero-hardware 5-Lesson Interactive ADS1299 Student Lab (`getting_started/interactive_lab.py`).

Walks students step-by-step through:
  Lesson 1: SPI Mode 1 (`CPOL=0, CPHA=1`), `SDATAC`, and reading `ID = 0x3E` (ADS1299-8)
  Lesson 2: 24-bit signed two's-complement ADC code -> microvolt conversion (`LSB = Vref / (Gain * 2^23)`)
  Lesson 3: TI SBAS499C internal `±1875 µV` (`1x`) calibration square wave verification
  Lesson 4: Canonical 49-byte `0xA5 0x5A` CRC-16/IBM-3740 packet framing & corruption detection
  Lesson 5: Selecting a 10-20 montage (`ssvep_8ch`) and observing occipital spectral peak SNR

Run interactively (`python3 getting_started/interactive_lab.py`) or in CI (`--non-interactive`).
"""

from __future__ import annotations

import argparse
import math
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "pc_tools" / "python"))
sys.path.insert(0, str(ROOT / "brain_regions"))

from brain_atlas import get_montage  # noqa: E402
from packet import Frame, codes_to_uv, crc16_ccitt, decode_packet, decode_status_word, encode_packet  # noqa: E402


def _pause(non_interactive: bool) -> None:
    if not non_interactive:
        try:
            input("  Press [Enter] for next lesson... ")
        except EOFError:
            pass


def main() -> int:
    ap = argparse.ArgumentParser(description="5-Lesson Virtual ADS1299 Interactive Student Lab")
    ap.add_argument("--non-interactive", action="store_true", help="Run all 5 lessons unattended for CI")
    args = ap.parse_args()

    print("=================================================================")
    print("  ADS1299-Core-SDK Virtual Student Lab (Zero Hardware Required)")
    print("=================================================================\n")

    # Lesson 1
    id_reg = 0x3E
    dev_id = (id_reg >> 2) & 0x03
    ch_id = id_reg & 0x03
    assert dev_id == 0x03 and ch_id == 0x02
    print("[Lesson 1/5] SPI Mode-1 Bring-Up & ID Register")
    print("  1. Reset pulse >= 2 tCLK, wait tPOR (>= 2^18 tCLK ~ 128 ms @ 2.048 MHz)")
    print("  2. Send SDATAC (0x11) before RREG — ADS1299 boots in RDATAC!")
    print(f"  3. Read REG 0x00 (ID) -> 0x{id_reg:02X} (DEV_ID=0b11 ADS1299, NU_CH=0b10 -> 8 channels)\n")
    _pause(args.non_interactive)

    # Lesson 2
    lsb_uv = codes_to_uv((1,), vref_volts=4.5, gain=24.0)[0]
    fs_uv = codes_to_uv(((1 << 23) - 1,), vref_volts=4.5, gain=24.0)[0]
    assert 0.0223 < lsb_uv < 0.0224
    print("[Lesson 2/5] 24-Bit Two's-Complement Scaling")
    print(f"  Vref = 4.5 V, PGA Gain = 24x -> 1 LSB = {lsb_uv:.5f} uV, Full-Scale = ±{fs_uv:.1f} uV\n")
    _pause(args.non_interactive)

    # Lesson 3
    cal_amp_uv = (4.5 / 2400.0) * 1e6  # TI SBAS499C 1x = Vref / 2400 = 1875 uV
    cal_code = int(round(cal_amp_uv / lsb_uv))
    recovered_uv = codes_to_uv((cal_code,), vref_volts=4.5, gain=24.0)[0]
    assert abs(recovered_uv - 1875.0) < 0.05
    print("[Lesson 3/5] Internal Calibration Square Wave (CONFIG2 = 0xD0)")
    print(f"  TI SBAS499C 1x Test Signal = ±(Vref / 2400) = ±{cal_amp_uv:.1f} uV (~±{cal_code} codes)\n")
    _pause(args.non_interactive)

    # Lesson 4
    frame = Frame(0, 0, 1, 4000, b"\xC0\x00\x00", (cal_code, -cal_code, 0, 0, 0, 0, 0, 0))
    raw = encode_packet(frame)
    dec = decode_packet(raw)
    st = decode_status_word(dec.status)
    assert len(raw) == 49 and st.header_valid and crc16_ccitt(b"123456789") == 0x29B1
    print("[Lesson 4/5] Canonical 49-Byte CRC-16 Packet Integrity")
    print(f"  Encoded 49-byte frame: sync=0x{raw[:2].hex().upper()} status_ok={st.header_valid} crc16=0x{raw[-2:].hex().upper()}\n")
    _pause(args.non_interactive)

    # Lesson 5
    montage = get_montage("ssvep_8ch")
    names = list(montage["channels"])
    assert len(names) == 8 and "O1" in names and "O2" in names
    # Synthesize 1 s of 12-Hz SSVEP at 250 SPS and verify 12-Hz DFT power > 10-Hz power
    srate = 250.0
    sig = [15.0 * math.sin(2.0 * math.pi * 12.0 * (n / srate)) for n in range(250)]

    def dft_power(freq: float) -> float:
        re = sum(x * math.cos(2.0 * math.pi * freq * (i / srate)) for i, x in enumerate(sig))
        im = sum(x * math.sin(2.0 * math.pi * freq * (i / srate)) for i, x in enumerate(sig))
        return (re * re + im * im) / (len(sig) ** 2)

    p12, p10 = dft_power(12.0), dft_power(10.0)
    assert p12 > p10 * 50.0
    print("[Lesson 5/5] 10-20 Montage Selection & SSVEP Spectral Verification")
    print(f"  Montage preset 'ssvep_8ch': {', '.join(names)}")
    print(f"  12.0 Hz target power = {p12:.2f} uV^2 vs 10.0 Hz non-target = {p10:.4f} uV^2 -> PASS!\n")

    print("All 5 ADS1299 Virtual Lab lessons completed successfully.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
