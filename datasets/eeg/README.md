# EEG Datasets & Reproducible Synthetic Fixtures

Use [`generate_synthetic_ads1299_dataset.py`](generate_synthetic_ads1299_dataset.py) to generate deterministic 8-channel ADS1299 recordings in both canonical 49-byte CRC-16 `.bin` format and microvolt `.csv` format:

```bash
python3 datasets/eeg/generate_synthetic_ads1299_dataset.py \
  --paradigm alpha --srate 250 --seconds 4 --out-prefix /tmp/ads1299_alpha
python3 pc_tools/python/packet_replay.py /tmp/ads1299_alpha.bin --summary
```

Supported synthetic paradigms: `alpha` (10 Hz eyes-closed), `ssvep` (12 Hz + 24 Hz harmonics), `p300` (periodic oddball ERP), `mi` (mu/beta ERD), and `test_signal` (ADS1299 calibration square wave).

## Recommended Public EEG Datasets (External Downloads)

| Dataset | Channels / Fs | Focus | Official Source |
|---|---|---|---|
| PhysioNet EEG Motor Movement/Imagery (EEGMMIDB) | 64 ch, 160 Hz | Resting eyes-open/closed & MI | https://physionet.org/content/eegmmidb/ |
| OpenNeuro Resting-State EEG collections | 32–64 ch, 250–1000 Hz | Spectral / QC / connectivity | https://openneuro.org/ |
| Sleep-EDF Database Expanded | 2–4 EEG ch, 100 Hz | Spectral & artifact benchmarks | https://physionet.org/content/sleep-edfx/ |
