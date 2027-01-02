# EEG Electrode Placement Systems & ADS1299 Montages

Machine-readable catalogs:
- [`electrodes_10_10.json`](electrodes_10_10.json) — 68 International 10–20 & ACNS-2016 10–10 positions, legacy alias table (`T3→T7`, `T4→T8`, `T5→P7`, `T6→P8`), and 2D unit-head projection coordinates.
- [`ads1299_montages.json`](ads1299_montages.json) — Standardized 8-, 16-, 32-, and 64-channel ADS1299 hardware montage presets with `SRB1` reference and `BIAS` guidance.
- [`../ads1299_montage_presets.h`](../ads1299_montage_presets.h) — Zero-heap C11 montage lookup table for MCU firmware and Linux gateways.

## Standardized ADS1299 Montage Presets

| Preset ID | Devices | Channels | Primary Paradigms | Electrodes (CH1 → CHN) |
|---|---:|---:|---|---|
| `general_8ch` | 1× ADS1299 | 8 | Resting alpha, bring-up, teaching | `Fp1, Fp2, C3, C4, P7, P8, O1, O2` |
| `ssvep_8ch` | 1× ADS1299 | 8 | SSVEP (CCA/FBCCA/TRCA/eTRCA), VEP | `PO7, PO3, POz, PO4, PO8, O1, Oz, O2` |
| `motor_imagery_8ch` | 1× ADS1299 | 8 | Motor Imagery (CSP/FBCSP/ERD-ERS) | `FC3, FCz, FC4, C3, Cz, C4, CP3, CP4` |
| `p300_8ch` | 1× ADS1299 | 8 | P300 / Oddball ERP (xDAWN + LDA) | `Fz, Cz, P3, Pz, P4, PO7, PO8, Oz` |
| `ear_eeg_8ch` | 1× ADS1299 | 8 | Wearable around-ear / ASSR | `FT7, T7, TP7, TP9, FT8, T8, TP8, TP10` |
| `research_16ch` | 2× ADS1299 | 16 | 10–20 clinical-style survey & hybrid BCI | 16-channel 10–20 set |
| `dense_32ch` | 4× ADS1299 | 32 | Whole-head ERP, connectivity, sleep | 32-channel 10–10 set |
| `full_64ch` | 8× ADS1299 | 64 | High-density 10–10 research & source imaging | 64-channel 10–10 set |

## Rendering 2D Scalp Topomap SVGs

```bash
python3 brain_regions/brain_atlas.py --montage motor_imagery_8ch --svg /tmp/mi_8ch.svg
python3 brain_regions/brain_atlas.py --montage full_64ch --svg /tmp/full_64ch.svg
```