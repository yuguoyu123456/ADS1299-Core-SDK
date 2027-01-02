# ADS1299 Product & Architecture Selection Guide

Practical decision matrix for product managers, system architects, and principal investigators designing 8- to 64-channel EEG/BCI instruments with **ADS1299-Core-SDK**.

## 1. Channel Count & SPI Topology Matrix

| Channels | ADS1299 Chips | Recommended Topology | Min SCLK @ 250 SPS | Min SCLK @ 1 kSPS | Recommended Compute Class |
|---:|---:|---|---:|---:|---|
| **8 CH** | 1× ADS1299 | Direct SPI Mode 1 + GPIO `DRDY` | ≥ 1 MHz | ≥ 2 MHz | Cortex-M4/M33, ESP32-S3, RP2040/RP2350, CH32V307 |
| **16 CH** | 2× ADS1299 | Shared SPI + 2 independent `CS` + shared 2.048 MHz `CLK` + tied `START` | ≥ 2 MHz | ≥ 4 MHz | STM32F4/H7, ESP32-S3/P4, HPM6750, i.MX RT1062 |
| **32 CH** | 4× ADS1299 | Shared SPI (or dual SPI) + 4 independent `CS` + low-jitter clock fanout | ≥ 4 MHz | ≥ 8 MHz | STM32H743, i.MX RT1170, Artix-7 / Gowin / Pango FPGA |
| **64 CH** | 8× ADS1299 | Dual/Quad SPI or FPGA parallel frame collector + 8 independent `CS` | ≥ 8 MHz | ≥ 16 MHz | FPGA (`firmware/fpga/`) + USB HS / Ethernet, or FPGA + Linux SBC |

Use [`hardware/multi_ads1299/spi_timing_and_noise_calculator.py`](../hardware/multi_ads1299/spi_timing_and_noise_calculator.py) to compute exact $t_{DRDY}$ margins, MSB-first frame budgets, and input-referred noise for any custom sample rate (`250..16000 SPS`).

## 2. Compute Platform Selection (MCU vs FPGA vs Linux SBC)

- **Choose MCU / RISC-V ([`firmware/mcu/`](../firmware/mcu/))** for wearable 8–16 CH headsets, ultra-low power battery operation, BLE/Wi-Fi streaming, and embedded on-chip biquad/Goertzel/LDA decoding ([`firmware/common/dsp/`](../firmware/common/dsp/)).
- **Choose FPGA ([`firmware/fpga/`](../firmware/fpga/))** for deterministic sub-microsecond multi-chip synchronization (32–64 CH), zero-jitter hardware trigger timestamping, and parallel SPI capture.
- **Choose Linux SBC ([`firmware/linux_compute/`](../firmware/linux_compute/))** (Rockchip `RK3568`/`RK3588`, Raspberry Pi 4/5, NVIDIA Jetson Orin) when running Python [`ads1299_eeg`](../eeg_analysis/python/ads1299_eeg/), LSL streaming, EDF+/BIDS archival, and WebSocket edge gateways locally on the device.

## 3. Host Transport Selection

| Transport | Practical 8-CH Max Rate | Typical Latency | Best Use Case |
|---|---|---|---|
| **UART (`≥ 230400`–`921600` baud)** | 250–1000 SPS | 1–4 ms | Bench bring-up, isolated UART-to-USB dongles |
| **USB CDC / Bulk** | 250–4000 SPS | 0.5–2 ms | Wired research amplifiers, multi-chip 16–32 CH |
| **BLE GATT** | 250 SPS (8 CH) or 1 Hz summary | 15–45 ms | Portable headsets, mobile/watch companions |
| **Wi-Fi / UDP / TCP** | 250–2000 SPS (8–32 CH) | 3–15 ms | Untethered high-density ambulatory BCI |
| **Ethernet + LSL** | 1000–4000 SPS (32–64 CH) | < 2 ms | Hyperscanning & multi-modal neuroscience labs |
