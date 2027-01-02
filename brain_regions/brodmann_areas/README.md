# Brodmann Areas (BA1–BA52)

Machine-readable catalog: [`brodmann_areas.json`](brodmann_areas.json) · CLI query: `python3 brain_regions/brain_atlas.py --ba <1..52>`

## Scientific Caution

Brodmann areas (Brodmann, 1909) are **historical cytoarchitectonic subdivisions**, not isolated functional modules and never identical to a single scalp EEG channel. Furthermore, numbers `BA12–BA16`, `BA27`, and `BA48–BA51` either originated in non-human comparative neuroanatomy, lacked human surface boundaries in Brodmann's 1909 atlas, or sit deep in insular/allocortical folds invisible to unmodeled scalp EEG.

[`brodmann_areas.json`](brodmann_areas.json) classifies all 52 entries (`BA01`–`BA52`) across four explicit **Scalp EEG Observability Tiers**:

| Tier | Meaning | Examples |
|---|---|---|
| `high_superficial` | Convexity gyri contributing strongly to mixed scalp EEG/ERP fields | `BA01`, `BA04` (M1), `BA06` (PMA/SMA), `BA07`, `BA09`, `BA18`, `BA19`, `BA22`, `BA39`, `BA40` |
| `moderate_sulcal_or_medial` | Sulcal walls or interhemispheric cortex with tangential/midline dipole projection | `BA03` (central sulcus), `BA17` (calcarine V1), `BA24`/`BA32` (ACC → `FCz`), `BA41` (A1 → `Cz`/`FCz`) |
| `deep_indirect` | Ventral, limbic, insular, or medial-temporal structures requiring SEEG or source modeling | `BA11`, `BA13`, `BA20`, `BA23`, `BA25–BA30`, `BA34–BA36`, `BA38`, `BA52` |
| `historical_or_nonhuman` | Comparative non-human or unmapped human Brodmann numbers retained for index completeness | `BA12`, `BA14`, `BA15`, `BA16`, `BA48`, `BA49`, `BA50`, `BA51` |

## Example Query

```bash
python3 brain_regions/brain_atlas.py --ba 4
python3 brain_regions/brain_atlas.py --ba 17
```