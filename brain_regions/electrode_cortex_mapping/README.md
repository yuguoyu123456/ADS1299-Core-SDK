# Electrode ↔ Cortex Mapping

Machine-readable lookup: [`electrode_cortex_mapping.json`](electrode_cortex_mapping.json) · CLI query: `python3 brain_regions/brain_atlas.py --electrode <label>`

## Core Scientific Principle

A scalp electrode measures a **volume-conducted, reference-dependent electric potential**, never an isolated Brodmann area. Each record in [`electrode_cortex_mapping.json`](electrode_cortex_mapping.json) provides:

1. **`primary_gyrus`** — Population-average underlying cortical gyrus from craniocerebral MRI/CT and neuronavigation studies (Homan et al., 1987; Herwig et al., 2003; Koessler et al., 2009).
2. **`approx_ba` & `secondary_ba`** — Primary and neighboring Brodmann areas commonly overlapping the sensor footprint.
3. **`variability_mm_sd`** — Typical inter-subject craniocerebral dispersion (6–12 mm SD across cranial landmarks).
4. **`artifact_notes`** — Practical electrophysiological contamination warnings (ocular EOG at `Fp1/Fp2/F7/F8`, temporalis EMG at `T7/T8`, occipital/neck EMG at `O1/O2`).
5. **`evidence_level`** — Explicit provenance (`population_mri_ct_projection`, `neuronavigation_tms_projection`, or `functional_paradigm_association`).

## Example Query

```bash
python3 brain_regions/brain_atlas.py --electrode Cz
python3 brain_regions/brain_atlas.py --electrode POz
```