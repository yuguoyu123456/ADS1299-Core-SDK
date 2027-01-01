# BCI Benchmark Datasets Catalog

Curated public BCI datasets compatible with the algorithms in [`bci/`](../../bci/) (CCA/FBCCA/TRCA for SSVEP, CSP/ERD-ERS for Motor Imagery, and ERP/LDA for P300). Download datasets directly from their official hosts and respect each dataset's citation and license terms.

| Paradigm | Dataset | Channels / Fs | Typical Use in `bci/` | Official Portal |
|---|---|---|---|---|
| **SSVEP** | Tsinghua Benchmark SSVEP (35 subjects, 40 targets) | 64 ch, 250 Hz | `bci/ssvep/` (CCA, FBCCA, TRCA) | https://bci.med.tsinghua.edu.cn/download.html |
| **SSVEP** | BETA Dataset (70 subjects, 40 targets) | 64 ch, 250 Hz | `bci/ssvep/` online ITR benchmarking | https://bci.med.tsinghua.edu.cn/download.html |
| **Motor Imagery** | BCI Competition IV Dataset 2a (4-class) | 22 EEG, 250 Hz | `bci/motor_imagery/csp_baseline.py` | https://www.bbci.de/competition/iv/ |
| **Motor Imagery** | BCI Competition IV Dataset 2b (2-class) | 3 bipolar EEG, 250 Hz | `bci/motor_imagery/erd_ers.py` | https://www.bbci.de/competition/iv/ |
| **P300** | BNCI Horizon 2020 P300 Speller | 8–32 ch, 256 Hz | `bci/p300/erp_baseline.py` | http://bnci-horizon-2020.eu/database/data-sets |

For quick offline testing without external downloads, run:

```bash
python3 datasets/eeg/generate_synthetic_ads1299_dataset.py --paradigm ssvep --seconds 5 --out-prefix /tmp/ssvep_sim
```
