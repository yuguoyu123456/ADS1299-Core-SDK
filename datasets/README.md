<p align="center">
  <img src="../assets/images/cartoon/06-eeg-bci-lab.jpg" alt="EEG and BCI Synthetic and Public Datasets" width="100%">
</p>

# Datasets

Dataset notes, metadata and download/preparation scripts for EEG and BCI examples.

Large public datasets should normally **not** be committed directly to this repository. Keep the repository lightweight and reproducible by providing:

- dataset name and official source;
- license / citation requirements;
- expected channel montage and sampling rate;
- download or preparation instructions;
- checksums where appropriate;
- scripts that convert data into examples used by `eeg_analysis/` and `bci/`.

## Available sections

- [`eeg/`](eeg/README.md) — general EEG dataset catalog + zero-dependency synthetic generator ([`generate_synthetic_ads1299_dataset.py`](eeg/generate_synthetic_ads1299_dataset.py)) outputting canonical 49-byte `.bin` and `.csv` files.
- [`bci/`](bci/README.md) — SSVEP (Tsinghua / BETA), motor-imagery (BCI Competition IV 2a/2b), and P300 (BNCI Horizon 2020) benchmark catalog.

Quick offline check:

```bash
python3 datasets/eeg/generate_synthetic_ads1299_dataset.py --paradigm alpha --seconds 4 --out-prefix /tmp/ads1299_alpha
python3 pc_tools/python/packet_replay.py /tmp/ads1299_alpha.bin --summary
```
