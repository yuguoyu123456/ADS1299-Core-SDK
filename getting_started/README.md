<p align="center">
  <img src="../assets/images/cartoon/02-bringup-adventure.jpg" alt="Five-step ADS1299 hardware bring-up sequence" width="100%">
</p>

# Getting Started & Virtual Student Lab

Follow this sequence when bringing up ADS1299 for the first time:

1. **Zero-Hardware Virtual Lab ([`interactive_lab.py`](interactive_lab.py))** — walk through SPI Mode-1 `ID` readback, 24-bit `µV` scaling, `±1875 µV` calibration square waves, 49-byte CRC-16 framing, and 10-20 SSVEP spectral SNR before touching hardware.
2. **Pre-SPI Multimeter Rail Check ([`FACTORY_BENCH_FCT_SOP.md`](../pcb_products/FACTORY_BENCH_FCT_SOP.md))** — verify `AVDD`, `AVSS`, `DVDD`, `VCAP1 ≈ AVSS + 1.2 V`, and `VREFP - AVSS ≈ 4.5 V` before driving SPI pins.
3. **Read Device ID (`probe_id.c`)** — verify reset, `SDATAC`, and `ID` readback (`0x3E` / `0x3D` / `0x3C`). If stuck, consult [`TROUBLESHOOTING_DECISION_TREE.md`](TROUBLESHOOTING_DECISION_TREE.md).
4. **Internal Calibration Square Wave (`internal_test.c`)** — confirm `±1875 µV` (`1×`) square-wave capture across all 8 channels without electrodes.
5. **Shorted-Input Noise Floor (`input_short.c`)** — verify `< 1.0 µVrms` (@ 250 SPS, Gain 24) before connecting analog leads.
6. **Stream Canonical 49-Byte Packets** — inspect, export EDF/BIDS, or grade with [`pc_tools/`](../pc_tools/) and [`integrations/mobile/web_pwa/`](../integrations/mobile/web_pwa/).
7. **Analyze EEG & Build BCI Pipelines** — continue into [`eeg_analysis/`](../eeg_analysis/) and [`bci/`](../bci/).

## Offline Verification (Zero Hardware Needed)

```bash
python3 tools/sdk_doctor.py --quick
python3 getting_started/interactive_lab.py --non-interactive
python3 datasets/eeg/generate_synthetic_ads1299_dataset.py --paradigm alpha --seconds 4 --bids --out-prefix /tmp/alpha
python3 pc_tools/python/packet_replay.py /tmp/alpha.bin --edf /tmp/alpha.edf --summary
python3 tests/validate_all_full_demos.py
```

## Quick Directory Links

| Task | Directory |
|---|---|
| Platform & topology selection guide | [`docs/PRODUCT_SELECTION_GUIDE.md`](../docs/PRODUCT_SELECTION_GUIDE.md) |
| MCU / RISC-V firmware (210 targets) | [`firmware/mcu/`](../firmware/mcu/) |
| FPGA Verilog RTL & demos (25 targets) | [`firmware/fpga/`](../firmware/fpga/) |
| Linux SBC userspace (8 families: Rockchip, Pi 4/5, Jetson) | [`firmware/linux_compute/`](../firmware/linux_compute/) |
| Shared ADS1299 C11 core driver & embedded DSP | [`firmware/core_driver/ads1299/`](../firmware/core_driver/ads1299/) · [`firmware/common/dsp/`](../firmware/common/dsp/) |
| UART / USB / BLE / Wi-Fi / Ethernet / LSL transports | [`firmware/transport/`](../firmware/transport/) |
| PC decoding, EDF/BIDS export, FCT runner & live plot | [`pc_tools/`](../pc_tools/) · [`pcb_products/`](../pcb_products/) |
| EEG filtering, PSD, ERP, connectivity (Python / MATLAB / R) | [`eeg_analysis/`](../eeg_analysis/) |
| SSVEP, Motor Imagery & P300 BCI | [`bci/`](../bci/) |
| Web PWA oscilloscope & cross-device gateways | [`integrations/`](../integrations/) |
| Neuroanatomy, Brodmann areas & 10-10 montages | [`brain_regions/`](../brain_regions/) |
