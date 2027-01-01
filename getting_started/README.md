<p align="center">
  <img src="../assets/images/cartoon/02-bringup-adventure.jpg" alt="Five-step ADS1299 hardware bring-up sequence" width="100%">
</p>

# Getting Started

Follow this order when bringing up ADS1299 for the first time:

1. **Check the hardware** — review power rails (`AVDD`/`AVSS`/`DVDD`/`VCAP1`), SPI Mode 1 (`CPOL=0, CPHA=1`), and pin assignments in [`hardware/ads1299_core_module/`](../hardware/ads1299_core_module/).
2. **Start with one chip** — bring up a single 8-channel ADS1299 before attempting 16–64 channel scaling.
3. **Read the device ID (`probe_id.c`)** — verify reset, `SDATAC`, and `ID` readback (`0x3E` / `0x3D` / `0x3C`).
4. **Run the internal test signal (`internal_test.c`)** — confirm digital frame capture across all active channels without electrodes.
5. **Check shorted-input noise (`input_short.c`)** — verify baseline noise floor before connecting analog leads.
6. **Stream canonical 49-byte packets** — decode and inspect with [`pc_tools/`](../pc_tools/).
7. **Analyze EEG and build BCI pipelines** — continue into [`eeg_analysis/`](../eeg_analysis/) and [`bci/`](../bci/).

## Offline Verification (No Hardware Needed)

Run the synthetic dataset generator, offline packet inspector, and full 241-target demo suite directly on a host machine:

```bash
python3 datasets/eeg/generate_synthetic_ads1299_dataset.py --paradigm alpha --seconds 4 --out-prefix /tmp/alpha
python3 pc_tools/python/packet_replay.py /tmp/alpha.bin --summary
python3 tests/validate_all_full_demos.py
```

## Quick Directory Links

| Task | Directory |
|---|---|
| MCU / RISC-V firmware (210 targets) | [`firmware/mcu/`](../firmware/mcu/) |
| FPGA Verilog RTL & demos (25 targets) | [`firmware/fpga/`](../firmware/fpga/) |
| Rockchip Linux SBC userspace (`RK3288`–`RK3588`) | [`firmware/linux_compute/`](../firmware/linux_compute/) |
| Shared ADS1299 C driver API | [`firmware/core_driver/ads1299/`](../firmware/core_driver/ads1299/) |
| UART / USB / BLE / Wi-Fi / Ethernet / LSL transports | [`firmware/transport/`](../firmware/transport/) |
| PC decoding, replay, CSV recording & live plot | [`pc_tools/`](../pc_tools/) |
| EEG filtering, PSD, ERP (Python / MATLAB / R) | [`eeg_analysis/`](../eeg_analysis/) |
| SSVEP, Motor Imagery & P300 BCI | [`bci/`](../bci/) |
| Synthetic & public EEG/BCI datasets | [`datasets/`](../datasets/) |
| Multi-ADS1299 16–64CH hardware specs | [`hardware/`](../hardware/) · [`docs/`](../docs/) |
