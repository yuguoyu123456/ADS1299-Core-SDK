# Brain Regions & EEG Electrode Localization

This directory is the **neuroanatomy, standardized scalp nomenclature, and ADS1299 channel-to-montage knowledge layer** of `ADS1299-Core-SDK`.

While `firmware/` and `hardware/` ensure reliable 24-bit analog-to-digital EEG acquisition, `brain_regions/` connects physical ADS1299 channels (`CH1..CH64`) to standardized ACNS-2016 10–20 / 10–10 scalp positions, approximate cortical projections, Brodmann cytoarchitectonic areas (`BA1..BA52`), and publication-clean 2D head topomaps.

## Contents

| Path | Description |
|---|---|
| [`brain_atlas.py`](brain_atlas.py) | Zero-dependency Python library & CLI for BA1–BA52 queries, legacy electrode normalization (`T3/T4/T5/T6` → `T7/T8/P7/P8`), 8/16/32/64-CH montage inspection, and 2D SVG head-topomap generation |
| [`ads1299_montage_presets.h`](ads1299_montage_presets.h) | Zero-heap C11 header mapping 8-, 16-, 32-, and 64-channel ADS1299 systems to standard ACNS-2016 electrode labels |
| [`brodmann_areas/brodmann_areas.json`](brodmann_areas/brodmann_areas.json) | Complete BA1–BA52 cytoarchitectonic catalog with anatomical lobe/gyrus, functional networks, scalp EEG observability tier, and historical caveats |
| [`eeg_electrode_systems/electrodes_10_10.json`](eeg_electrode_systems/electrodes_10_10.json) | 68 standardized 10–20 / 10–10 positions, legacy alias table, and 2D azimuthal equidistant unit-head coordinates |
| [`eeg_electrode_systems/ads1299_montages.json`](eeg_electrode_systems/ads1299_montages.json) | Canonical 8CH (`general_8ch`, `ssvep_8ch`, `motor_imagery_8ch`, `p300_8ch`, `ear_eeg_8ch`), 16CH (`research_16ch`), 32CH (`dense_32ch`), and 64CH (`full_64ch`) ADS1299 presets |
| [`electrode_cortex_mapping/electrode_cortex_mapping.json`](electrode_cortex_mapping/electrode_cortex_mapping.json) | Literature-backed population-template scalp-to-cortex projections with standard deviation (mm), artifact warnings, and explicit evidence levels |

## Quick Usage

```bash
# List all 8 / 16 / 32 / 64-channel ADS1299 montage presets
python3 brain_regions/brain_atlas.py --list-montages

# Inspect the 8-channel SSVEP montage (ADS1299 pin -> 10-10 label -> approximate cortex)
python3 brain_regions/brain_atlas.py --montage ssvep_8ch

# Normalize legacy T3 or inspect C3 cortical projection & artifact profile
python3 brain_regions/brain_atlas.py --electrode T3
python3 brain_regions/brain_atlas.py --electrode C3

# Query Brodmann Area 17 (V1) or export a 64-channel 2D SVG head topomap
python3 brain_regions/brain_atlas.py --ba 17
python3 brain_regions/brain_atlas.py --montage full_64ch --svg /tmp/montage_64ch.svg
```

## Scientific Rule: Volume Conduction & Localization Limits

> **A scalp electrode is never a one-to-one label for an isolated Brodmann area.**

Head geometry, skull/CSF conductivity, sulcal vs. gyral dipole orientation, reference choice (`SRB1`, linked mastoids, CAR), and placement error cause every scalp channel to observe a spatially mixed electric field. Individual structural MRI, digitized electrode coordinates, and biophysical source modeling are required whenever anatomical generator claims are made.

## Primary References

- Jasper HH. *The ten-twenty electrode system of the International Federation.* Electroencephalogr Clin Neurophysiol. 1958;10:371–375.
- Acharya JN, et al. *American Clinical Neurophysiology Society Guideline 2: Guidelines for Standard Electrode Position Nomenclature.* J Clin Neurophysiol. 2016;33(4):308–313.
- Oostenveld R, Praamstra P. *The five percent electrode system for high-resolution EEG and ERP measurements.* Clin Neurophysiol. 2001;112(4):713–719.
- Homan RW, Herman J, Purdy P. *Cerebral location of international 10-20 system electrode placement.* Electroencephalogr Clin Neurophysiol. 1987;66(4):376–382.
- Herwig U, Satrapi P, Schönfeldt-Lecuona C. *Using the international 10-20 EEG system for positioning of transcranial magnetic stimulation.* Brain Topogr. 2003;16(2):95–99.
- Koessler L, et al. *Automated cortical projection of EEG sensors: anatomical correlation via the international 10-10 system.* NeuroImage. 2009;46(1):64–72.