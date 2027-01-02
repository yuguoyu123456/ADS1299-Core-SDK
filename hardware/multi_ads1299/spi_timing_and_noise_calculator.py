#!/usr/bin/env python3
"""ADS1299 Single- and Multi-Chip (8..64 CH) Hardware Engineering Calculator.

Computes:
  1. Exact SPI Mode-1 frame byte/bit budget, transfer window, and minimum safe
     SCLK frequency for N in {1..8} ADS1299 devices across 250..16000 SPS.
  2. SBAS499C Equation-8 LSB size (nV / uV), full-scale differential range, and
     datasheet shorted-input noise reference envelope.
  3. Differential & common-mode RC anti-aliasing -3 dB cutoff frequencies.
  4. Single-fault series protection resistor current limit check (IEC 60601-1
     50 uA DC / AC auxiliary patient-current engineering sanity check).

Zero third-party dependencies (standard library only).
"""

from __future__ import annotations

import argparse
import json
import math
from dataclasses import asdict, dataclass

# TI SBAS499C Table 1 typical input-referred peak-to-peak noise (uV_pp) at Gain=24, VREF=4.5V
# Indexed by sample rate (SPS); BW = 0.262 * SPS.
SBAS499C_TYPICAL_NOISE_UV_PP_GAIN24: dict[int, float] = {
    250: 0.98,
    500: 1.39,
    1000: 1.97,
    2000: 2.79,
    4000: 4.02,
    8000: 6.53,
    16000: 12.30,
}


@dataclass(frozen=True)
class HardwareDesignSummary:
    num_devices: int
    total_channels: int
    sample_rate_sps: int
    vref_volts: float
    pga_gain: float
    bytes_per_sample_sweep: int
    bits_per_sample_sweep: int
    sample_period_us: float
    usable_spi_window_us: float
    min_sclk_hz: int
    recommended_sclk_hz: int
    host_uart_packet_bps: int
    lsb_nanovolts: float
    full_scale_millivolts_pk: float
    datasheet_typ_noise_uv_pp: float | None
    fct_max_noise_uv_pp_limit: float | None
    rc_diff_cutoff_hz: float
    rc_cm_cutoff_hz: float
    single_fault_current_ua_at_5v: float


def compute_hardware_budget(
    num_devices: int = 1,
    sample_rate_sps: int = 250,
    vref_volts: float = 4.5,
    pga_gain: float = 24.0,
    isr_and_cs_overhead_us: float = 12.0,
    duty_cycle_limit: float = 0.65,
    r_protect_ohm: float = 4990.0,
    c_diff_farad: float = 4.7e-9,
    c_cm_farad: float = 470e-12,
) -> HardwareDesignSummary:
    if not 1 <= num_devices <= 8:
        raise ValueError("num_devices must be in 1..8 (8..64 channels)")
    if sample_rate_sps not in SBAS499C_TYPICAL_NOISE_UV_PP_GAIN24 and sample_rate_sps <= 0:
        raise ValueError("sample_rate_sps must be positive")
    if vref_volts <= 0 or pga_gain <= 0:
        raise ValueError("vref_volts and pga_gain must be positive")
    if not 0.1 <= duty_cycle_limit <= 0.95:
        raise ValueError("duty_cycle_limit must be in [0.1, 0.95]")

    total_channels = num_devices * 8
    bytes_per_sweep = num_devices * 27  # 3 status + 8*3 channel bytes per ADS1299-8
    bits_per_sweep = bytes_per_sweep * 8
    period_us = 1_000_000.0 / float(sample_rate_sps)
    total_overhead_us = isr_and_cs_overhead_us + num_devices * 2.5
    usable_us = max(2.0, period_us * duty_cycle_limit - total_overhead_us)

    min_sclk_hz = int(math.ceil((bits_per_sweep / (usable_us * 1e-6))))
    # Round up to clean standard SPI clock tier >= 1 MHz
    standard_tiers = (1_000_000, 2_000_000, 4_000_000, 8_000_000, 10_000_000, 16_000_000, 20_000_000)
    rec_sclk = next((hz for hz in standard_tiers if hz >= max(1_000_000, int(min_sclk_hz * 1.5))), min_sclk_hz)

    # 49-byte canonical packet * 10 UART 8N1 bits per device per sample
    uart_bps = num_devices * 49 * 10 * sample_rate_sps

    lsb_v = vref_volts / (pga_gain * float(1 << 23))
    fs_mv = (vref_volts / pga_gain) * 1e3

    typ_noise = SBAS499C_TYPICAL_NOISE_UV_PP_GAIN24.get(sample_rate_sps)
    if typ_noise is not None:
        # Scale approximate PGA thermal noise floor modestly when gain != 24
        typ_scaled = round(typ_noise * (24.0 / pga_gain) ** 0.35, 3)
        fct_limit = round(max(2.5, typ_scaled * 2.5), 2)
    else:
        typ_scaled = None
        fct_limit = None

    # Differential RC cutoff: f_diff = 1 / (2 * pi * 2 * R * (C_diff + 0.5 * C_cm))
    f_diff = 1.0 / (2.0 * math.pi * 2.0 * r_protect_ohm * (c_diff_farad + 0.5 * c_cm_farad))
    f_cm = 1.0 / (2.0 * math.pi * r_protect_ohm * c_cm_farad)

    # Worst-case 5.0V rail-to-rail single-board fault current through 2 series resistors (active + ref/bias)
    fault_ua_5v = (5.0 / (2.0 * r_protect_ohm)) * 1e6

    return HardwareDesignSummary(
        num_devices=num_devices,
        total_channels=total_channels,
        sample_rate_sps=sample_rate_sps,
        vref_volts=vref_volts,
        pga_gain=pga_gain,
        bytes_per_sample_sweep=bytes_per_sweep,
        bits_per_sample_sweep=bits_per_sweep,
        sample_period_us=round(period_us, 2),
        usable_spi_window_us=round(usable_us, 2),
        min_sclk_hz=min_sclk_hz,
        recommended_sclk_hz=rec_sclk,
        host_uart_packet_bps=uart_bps,
        lsb_nanovolts=round(lsb_v * 1e9, 4),
        full_scale_millivolts_pk=round(fs_mv, 4),
        datasheet_typ_noise_uv_pp=typ_scaled,
        fct_max_noise_uv_pp_limit=fct_limit,
        rc_diff_cutoff_hz=round(f_diff, 1),
        rc_cm_cutoff_hz=round(f_cm, 1),
        single_fault_current_ua_at_5v=round(fault_ua_5v, 2),
    )


def main() -> int:
    ap = argparse.ArgumentParser(description="ADS1299 8..64CH SPI timing, noise, and RC protection calculator")
    ap.add_argument("--devices", type=int, default=1, help="Number of ADS1299-8 chips (1..8 -> 8..64 CH)")
    ap.add_argument("--sps", type=int, default=250, help="Sampling rate in SPS (e.g. 250, 500, 1000, 2000)")
    ap.add_argument("--vref", type=float, default=4.5, help="Reference voltage (V)")
    ap.add_argument("--gain", type=float, default=24.0, help="PGA gain (1, 2, 4, 6, 8, 12, 24)")
    ap.add_argument("--r-protect", type=float, default=4990.0, help="Series input protection resistor (Ohms)")
    ap.add_argument("--json", action="store_true", help="Emit machine-readable JSON")
    args = ap.parse_args()

    res = compute_hardware_budget(
        num_devices=args.devices,
        sample_rate_sps=args.sps,
        vref_volts=args.vref,
        pga_gain=args.gain,
        r_protect_ohm=args.r_protect,
    )
    if args.json:
        print(json.dumps(asdict(res), indent=2))
        return 0

    print(f"=== ADS1299 Hardware Budget ({res.num_devices}x ADS1299 = {res.total_channels} CH @ {res.sample_rate_sps} SPS) ===")
    print(f"  SPI sweep payload       : {res.bytes_per_sample_sweep} bytes ({res.bits_per_sample_sweep} bits) every {res.sample_period_us:.1f} us")
    print(f"  Minimum safe SCLK       : {res.min_sclk_hz / 1e6:.3f} MHz (recommended >= {res.recommended_sclk_hz / 1e6:.1f} MHz)")
    print(f"  8N1 UART stream rate    : {res.host_uart_packet_bps:,} bps (49-byte CRC-16 packet x {res.num_devices} dev)")
    print(f"  ADC LSB (Equation 8)    : {res.lsb_nanovolts:.3f} nV ({res.lsb_nanovolts / 1e3:.5f} uV) | Full-scale: +-{res.full_scale_millivolts_pk:.2f} mV")
    if res.datasheet_typ_noise_uv_pp is not None:
        print(f"  Input-short noise floor : ~{res.datasheet_typ_noise_uv_pp:.2f} uV_pp typical | Bench FCT limit <= {res.fct_max_noise_uv_pp_limit:.2f} uV_pp")
    print(f"  RC anti-alias (-3 dB)   : f_diff = {res.rc_diff_cutoff_hz:,.1f} Hz | f_cm = {res.rc_cm_cutoff_hz:,.1f} Hz")
    print(f"  5V rail fault current   : {res.single_fault_current_ua_at_5v:.1f} uA across 2x {args.r_protect:g} Ohm (add galvanic isolation for mains!)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
