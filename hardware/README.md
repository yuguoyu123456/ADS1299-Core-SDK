# Hardware Reference Architecture

Open-source analog front-end checklists, machine-readable pinouts, passive BOM templates, and multi-chip SPI timing/noise calculators for **ADS1299-Core-SDK**.

## Contents

- [`ads1299_core_module/`](ads1299_core_module/) — Single-chip ADS1299-4/6/8 bring-up checklist, [`pinout_and_rails.json`](ads1299_core_module/pinout_and_rails.json) (keyed 2×10 host header + `VCAP1`/`VREFP` checkpoints), and [`bom_core_module.csv`](ads1299_core_module/bom_core_module.csv) (`C0G/NP0` anti-aliasing, `0.1%` protection resistors, ultra-low-leakage ESD, low-noise LDOs).
- [`multi_ads1299/`](multi_ads1299/) — 16-, 32-, and 64-channel shared-SPI independent-`CS` scaling guide plus [`spi_timing_and_noise_calculator.py`](multi_ads1299/spi_timing_and_noise_calculator.py).
- [`accessories/`](accessories/) — Electrodes, caps, touch-proof DIN 42802 leads, and galvanic isolation notes.
- [`../pcb_products/`](../pcb_products/) — Frontline PCBA assembly & bench FCT SOP ([`FACTORY_BENCH_FCT_SOP.md`](../pcb_products/FACTORY_BENCH_FCT_SOP.md)), release schema, and open-hardware safety boundary.

## Quick Hardware Budget Calculation

```bash
# Single 8-channel module @ 250 SPS, Gain=24
python3 hardware/multi_ads1299/spi_timing_and_noise_calculator.py --devices 1 --sps 250

# 64-channel (8x ADS1299) high-density cap @ 1000 SPS
python3 hardware/multi_ads1299/spi_timing_and_noise_calculator.py --devices 8 --sps 1000
```
