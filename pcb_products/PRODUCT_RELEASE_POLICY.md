# ADS1299 Open Hardware Revision & Release Policy

This policy defines the minimum engineering documentation and measured verification evidence expected before an open-source ADS1299 PCB revision is tagged in `ADS1299-Core-SDK`.

## 1. Revision Identity

Each open-hardware revision record must state:

- Board name and channel topology (`8CH` / `16CH` / `32CH` / `64CH`)
- Hardware revision tag (e.g., `RevA`, `Rev1.2`) and silkscreen marking
- Release date (`YYYY-MM-DD`)
- Compatible `ADS1299-Core-SDK` firmware / packet protocol version
- Status: `Prototype`, `Engineering-Sample`, `Reference-Hardware`, or `Bench-Tested`

## 2. Required Technical Artifacts

- Electrical schematic and block architecture (`AVDD`/`AVSS`/`DVDD` partitioning, `SRB1`/`SRB2`, `BIAS` loop)
- Host connector pinout matching [`../hardware/ads1299_core_module/pinout_and_rails.json`](../hardware/ads1299_core_module/pinout_and_rails.json)
- Bill of Materials (dielectric grades `C0G/NP0` vs `X7R`, resistor tolerances, ESD leakage specs)
- Clocking (`2.048 MHz` internal vs external `CLKSEL` fan-out) and `VCAP1..4` / `VREFP` decoupling values
- Open-hardware, firmware, and documentation licenses

## 3. Measured Bench Evidence vs Designed Targets

Every revision must distinguish **designed specifications** from **measured bench results** using [`FACTORY_BENCH_FCT_SOP.md`](FACTORY_BENCH_FCT_SOP.md) and [`../pc_tools/python/fct_bench_runner.py`](../pc_tools/python/fct_bench_runner.py):

1. Pre-SPI 5-point rail check (`DVDD`, `AVDD`, `AVSS`, `VCAP1 - AVSS ≈ 1.20 V`, quiescent current)
2. Internal `4.50 V` reference check (`VREFP - AVSS` after `CONFIG3.PD_REFBUF = 1` + 150 ms)
3. SPI Mode-1 `ID` readback (`0x3E` / `0x3D` / `0x3C`) and register write/verify
4. Internal test square-wave capture (`0` CRC errors, `0` sequence gaps, `< 5%` inter-channel spread)
5. Shorted-input (`MUX = SHORT`, Gain = 24, 250 SPS) RMS and peak-to-peak µV noise floor

## 4. Change Control & Responsible Claims

- Any change affecting analog noise, input protection, pinout, or power rails requires a new hardware revision identifier and fresh FCT capture evidence.
- Never describe an open-source board as clinically validated, diagnostic, therapeutic, or medically certified unless supported by formal regulatory clearance.
- Validate release metadata against [`templates/hardware_release.schema.json`](templates/hardware_release.schema.json).
