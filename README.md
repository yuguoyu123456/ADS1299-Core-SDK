<p align="center">
  <img src="assets/images/cartoon/01-hero.jpg" alt="ADS1299-Core-SDK overview" width="100%">
</p>

<h1 align="center">ADS1299-Core-SDK</h1>

<p align="center">
  Open-source EEG acquisition, signal processing, and multi-paradigm BCI engineering stack built around the TI ADS1299 24-bit analog front-end.
</p>

<p align="center">
  <a href="https://github.com/yuguoyu123456/ADS1299-Core-SDK/actions/workflows/core-ci.yml"><img src="https://github.com/yuguoyu123456/ADS1299-Core-SDK/actions/workflows/core-ci.yml/badge.svg" alt="core-ci"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-MIT-blue.svg?style=flat-square" alt="MIT License"></a>
  <a href="firmware/mcu/"><img src="https://img.shields.io/badge/MCU_%2F_RISC--V-210_targets-2563EB?style=flat-square" alt="210 MCU and RISC-V targets"></a>
  <a href="firmware/fpga/"><img src="https://img.shields.io/badge/FPGA-25_Verilog_targets-0D9488?style=flat-square" alt="25 FPGA targets"></a>
  <a href="firmware/linux_compute/"><img src="https://img.shields.io/badge/Linux_SBC-8_SoC_Families-EA580C?style=flat-square" alt="8 Linux SBC families"></a>
  <a href="eeg_analysis/"><img src="https://img.shields.io/badge/EEG_%26_BCI-C11_%7C_Python_%7C_MATLAB_%7C_R-7C3AED?style=flat-square" alt="C11 Python MATLAB R"></a>
</p>

<p align="center">
  <strong>English</strong> | <a href="README_CN.md">简体中文</a>
</p>

<p align="center">
  <a href="#quick-start">Quick Start</a> ·
  <a href="getting_started/">Getting Started</a> ·
  <a href="docs/PRODUCT_SELECTION_GUIDE.md">Selection Guide</a> ·
  <a href="firmware/mcu/">MCU &amp; RISC-V</a> ·
  <a href="firmware/fpga/">FPGA RTL</a> ·
  <a href="firmware/linux_compute/">Linux SBC</a> ·
  <a href="eeg_analysis/">EEG Analysis</a> ·
  <a href="bci/">BCI</a> ·
  <a href="integrations/mobile/web_pwa/">Web PWA</a> ·
  <a href="docs/SUPPORT_MATRIX.md">Support Matrix</a>
</p>

---

**ADS1299-Core-SDK** unifies the complete TI ADS1299 EEG & BCI engineering stack in a single open-source MIT repository:

- **Datasheet-exact C11 Core & Embedded DSP**: Portable zero-heap ADS1299-4/6/8 driver (`tSCCS` / `tSDECODE` timing guards, parallel multi-chip 8–64CH synchronization, AC/DC lead-off impedance estimation) plus on-chip C11 SPSC ring buffer, 50/60 Hz notch & bandpass biquads, Goertzel SSVEP, and linear LDA ([`firmware/core_driver/ads1299/`](firmware/core_driver/ads1299/), [`firmware/common/dsp/`](firmware/common/dsp/)).
- **243 Hardware Reference Targets**: **210 MCU & RISC-V** packages, **25 vendor-neutral FPGA Verilog** packages (streaming 49-byte hardware CRC-16 UART top-level), and **8 Linux SBC** userspace `spidev`/`gpiochip` (GPIO v2/v1) ports covering **Rockchip (`RK3288`–`RK3588`), Raspberry Pi 4/5, and NVIDIA Jetson Orin**.
- **Hardware Bench & Factory QA**: Machine-readable pinout/rails, low-noise C0G/0.1% BOM, 1–8× ADS1299 SPI bandwidth & noise calculator, frontline *Poka-Yoke* multimeter FCT SOP (`E01..E12`), and automated `.bin` bench grader ([`hardware/`](hardware/), [`pcb_products/`](pcb_products/)).
- **Neuroanatomy, EDF/BIDS & Multi-Paradigm BCI**: 52 Brodmann areas + 68-site 10-10 atlas + SVG head topomap generator ([`brain_regions/`](brain_regions/)), 16-bit EDF & BIDS-EEG exporters, Python/MATLAB/R EEG analysis (`IAF`, `SEF95`, `iCoh`, `wPLI`, entropy), SSVEP (`CCA`, `FBCCA`, `TRCA`, `eTRCA`), Motor Imagery (`CSP`, `FBCSP`, Riemannian), P300 (`xDAWN`), and a zero-build **Web PWA Oscilloscope & FFT Viewer** ([`integrations/mobile/web_pwa/`](integrations/mobile/web_pwa/)).

Implementation maturity differs across platforms. Host-simulated builds, vendor-toolchain `Compiles` checks (14 MCUs), and physical `Bench-tested` hardware results are tracked transparently in [`docs/SUPPORT_MATRIX.md`](docs/SUPPORT_MATRIX.md).

---

## Quick Start

Verify your environment, walk through the 5-lesson virtual ADS1299 lab, export EDF/BIDS recordings, and run all **243** end-to-end MCU, FPGA, and Linux SBC demos without physical hardware:

```bash
git clone https://github.com/yuguoyu123456/ADS1299-Core-SDK.git
cd ADS1299-Core-SDK

# 1. One-command toolchain & repository healthcheck
python3 tools/sdk_doctor.py --quick

# 2. Zero-hardware 5-lesson interactive student lab
python3 getting_started/interactive_lab.py --non-interactive

# 3. Generate synthetic 8-CH 250 SPS EEG, verify CRC-16, and export 16-bit EDF + BIDS metadata
python3 datasets/eeg/generate_synthetic_ads1299_dataset.py --paradigm alpha --seconds 4 --bids --out-prefix /tmp/alpha
python3 pc_tools/python/packet_replay.py /tmp/alpha.bin --edf /tmp/alpha.edf --summary

# 4. Compile & execute all 210 MCU demos, 25 FPGA Verilog sims, and 8 Linux SBC CLI demos
python3 tests/validate_all_full_demos.py
```

---

## Directory Index

| Area | Path | Contents |
|---|---|---|
| First-time & student lab | [`getting_started/`](getting_started/) | 5-step hardware bring-up, [`interactive_lab.py`](getting_started/interactive_lab.py), and [`TROUBLESHOOTING_DECISION_TREE.md`](getting_started/TROUBLESHOOTING_DECISION_TREE.md) |
| Hardware & SPI calculators | [`hardware/`](hardware/) | Core module pinout JSON, C0G/LDO BOM CSV, 8–64CH [`spi_timing_and_noise_calculator.py`](hardware/multi_ads1299/spi_timing_and_noise_calculator.py), safety isolation |
| Factory & bench FCT QA | [`pcb_products/`](pcb_products/) | Frontline multimeter & *Poka-Yoke* SOP ([`FACTORY_BENCH_FCT_SOP.md`](pcb_products/FACTORY_BENCH_FCT_SOP.md)), fault codes `E01..E12`, [`fct_bench_runner.py`](pc_tools/python/fct_bench_runner.py) |
| Core C11 driver | [`firmware/core_driver/ads1299/`](firmware/core_driver/ads1299/) | Shared ADS1299-4/6/8 registers, timing guards, parallel multi-chip sync, BIAS, LOFF impedance, and frame parser |
| Embedded C11 DSP | [`firmware/common/dsp/`](firmware/common/dsp/) | Lock-free SPSC ring buffer, DF2T 50/60 Hz notch/bandpass biquads, AC LOFF demodulator, Goertzel SSVEP, linear LDA |
| MCU & RISC-V (210) | [`firmware/mcu/`](firmware/mcu/) | 210 targets with `ads1299_port/`, board config/binding, progressive examples, and `examples/*_full_demo.c` |
| FPGA RTL (25) | [`firmware/fpga/`](firmware/fpga/) | 25 packages with Mode-1 SPI master, header-checked frame parser, streaming CRC-16 UART top-level, and Verilog testbenches |
| Linux SBC (8) | [`firmware/linux_compute/`](firmware/linux_compute/) | 6 Rockchip (`RK3288`–`RK3588`), Raspberry Pi 4/5 (`BCM2711_BCM2712`), and NVIDIA Jetson (`Orin_Nano_NX`) `spidev`/`gpiochip` ports |
| Packet & 6 transports | [`firmware/common/data_packet/`](firmware/common/data_packet/), [`firmware/transport/`](firmware/transport/) | 49-byte CRC-16 codec + stream resynchronizer; UART (`>= 230400` baud), USB, BLE, Wi-Fi, Ethernet, and LSL bridge |
| PC & clinical export tools | [`pc_tools/`](pc_tools/) | `packet.py`, `packet_replay.py` (CSV / 16-bit EDF / BIDS), `fct_bench_runner.py`, `record_csv.py`, `live_plot.py` |
| Datasets & simulator | [`datasets/`](datasets/) | Synthetic `.bin`/`.csv`/BIDS generator (`alpha`, `ssvep`, `p300`, `mi`, `test_signal`, `input_short` + artifacts) & public dataset index |
| EEG analysis | [`eeg_analysis/`](eeg_analysis/) | Python (`ads1299_eeg`), MATLAB/Octave (`+ads1299eeg`), and R (`ads1299eeg`): PSD, IAF, SEF95, ERP, iCoh, wPLI, entropy |
| Multi-paradigm BCI | [`bci/`](bci/) | SSVEP (`CCA`, `FBCCA`, `TRCA`, `eTRCA`), Motor Imagery (`CSP`, `FBCSP`, Riemannian), P300 (`xDAWN`), Shrinkage LDA -> C11 export |
| Web PWA & cross-device | [`integrations/`](integrations/) | Instrument-grade [`web_pwa/`](integrations/mobile/web_pwa/) (live FFT, 10-20 LOFF map, `.bin` replay), WebSocket gateway, MQTT/BLE/XR/Ear-EEG bridges |
| Neuroanatomy & montages | [`brain_regions/`](brain_regions/) | BA1–BA52 JSON, 68-electrode 10-10 coordinates, 8–64CH ADS1299 montage presets (`.json` + C11 `.h`), [`brain_atlas.py`](brain_regions/brain_atlas.py) SVG topomaps |
| Docs, selection & CI | [`docs/`](docs/), [`tests/`](tests/), [`tools/`](tools/) | [`PRODUCT_SELECTION_GUIDE.md`](docs/PRODUCT_SELECTION_GUIDE.md), [`SUPPORT_MATRIX.md`](docs/SUPPORT_MATRIX.md), [`sdk_doctor.py`](tools/sdk_doctor.py), full C/Python/Verilog test suites |

---

## Bring-Up Sequence

<p align="center">
  <img src="assets/images/cartoon/02-bringup-adventure.jpg" alt="Five-step ADS1299 hardware bring-up sequence" width="100%">
</p>

Each hardware target follows a fixed five-step bring-up order so power-rail, SPI Mode-1 timing, and analog noise issues are isolated before connecting human electrodes:

| Step | Example / SOP | What it verifies |
|---:|---|---|
| 1 | `board/board_ads1299_config.h` + [`FACTORY_BENCH_FCT_SOP.md`](pcb_products/FACTORY_BENCH_FCT_SOP.md) | Pre-SPI multimeter checks (`VCAP1 ≈ AVSS + 1.2 V`, `VREFP ≈ 4.5 V`), SPI Mode 1 (`CPOL=0, CPHA=1`), software `CS` |
| 2 | `examples/probe_id.c` | Hardware reset, `SDATAC`, and `ID` register readback (`0x3E` / `0x3D` / `0x3C`) |
| 3 | `examples/internal_test.c` | TI SBAS499C internal `±1875 µV` (`1×`) square-wave test signal across all 8 channels |
| 4 | `examples/input_short.c` | Shorted-input (`CHnSET = 0x01`) RTI noise floor (`< 1.0 µVrms` @ 250 SPS, Gain 24) |
| 5 | `examples/eeg_250sps.c`, `stream_bounded.c`, `*_full_demo.c` | 250 SPS `RDATAC` acquisition, ring-buffer decoupling, and 49-byte CRC-16 packet streaming |

---

## System Architecture

<p align="center">
  <img src="assets/images/cartoon/03-fullstack-architecture.jpg" alt="End-to-end ADS1299 EEG and BCI architecture" width="100%">
</p>

```mermaid
flowchart LR
    A["10-20 Cap / Dry-Wet Electrodes"] --> B["ADS1299 AFE\n(8-64 CH, 24-bit)"]
    B --> C["Core Driver + C11 DSP\n210 MCUs / 25 FPGAs / 8 Linux SBCs"]
    C --> D["49-Byte CRC-16 Packet\nUART / USB / BLE / Wi-Fi / Eth / LSL"]
    D --> E["Host, EDF/BIDS & Web PWA\npc_tools / integrations"]
    E --> F["EEG Analysis\nPython / MATLAB / R"]
    F --> G["Multi-Paradigm BCI\nSSVEP / Motor Imagery / P300"]
```

All ADS1299 register definitions, channel/BIAS/SRB/lead-off helpers, and 24-bit two's-complement decoding live strictly inside [`firmware/core_driver/ads1299/`](firmware/core_driver/ads1299/). MCU and Linux ports implement only SPI transfer, GPIO write/read, and microsecond delay callbacks; FPGA RTL transports bytes and validates frames without embedding ADS1299 register policy.

---

## Hardware Targets (210 MCUs, 25 FPGAs, 8 Linux SBCs)

<p align="center">
  <img src="assets/images/cartoon/04-hardware-targets-241.jpg" alt="210 MCUs and RISC-V, 25 FPGAs, and 8 Linux SBCs sharing one ADS1299 core" width="100%">
</p>

- **MCU & RISC-V ([`firmware/mcu/`](firmware/mcu/), 210 targets):** 85 ranked packages ([`catalog.json`](firmware/mcu/catalog.json)), 100 extended packages ([`catalog_101_200.json`](firmware/mcu/catalog_101_200.json)), and 25 high-volume domestic MCU/RISC-V targets ([`catalog_china_popular.json`](firmware/mcu/catalog_china_popular.json)) covering STM32/STM8, ESP32/S3/C2/C3/C5/C6/H2/P4, NXP i.MX RT/MCX/LPC, TI MSPM0/SimpleLink/TM4C/C2000, Nordic nRF52/53/54/91, Raspberry Pi RP2040/RP2350, Renesas RA/RX, Microchip SAM/PIC/AVR, Infineon, Silicon Labs, GigaDevice GD32/GD32VF, WCH CH32V/CH58x/CH59x, HPMicro HPM5300/6200/6750, Artery AT32, Geehy APM32, HDSC HC32, MindMotion MM32, Nationstech N32, Nuvoton, Puya PY32, CW32, AirM2M, STC AI8051U, Bouffalo Lab, Milk-V, and Kendryte K210/K230.
- **FPGA ([`firmware/fpga/`](firmware/fpga/), 25 targets):** AMD/Xilinx, Intel/Altera, Lattice, Microchip PolarFire, Pango Micro (`PGL22G`/`PGL50H`/`PG2L100H`), Gowin (`GW1N`/`GW1NSR`/`GW2A`/`GW5A`), Anlogic (`EG4`/`EF2`/`PH1A`), Fudan Micro (`FMQL`/`JFM7K`), CME Jingwei (`HME_M7`), Tang, and Efinix — all verified in Icarus Verilog.
- **Linux Compute ([`firmware/linux_compute/`](firmware/linux_compute/), 8 targets):** Rockchip (`RK3288`, `RK3399`, `RK3566`, `RK3568`, `RK3576`, `RK3588`), **Raspberry Pi 4/5 (`BCM2711_BCM2712`)**, and **NVIDIA Jetson (`Orin_Nano_NX`)** with Linux GPIO v2 + v1 character-device support and CLI demos.

---

## Multi-Device Scaling (8 to 64 Channels)

<p align="center">
  <img src="assets/images/cartoon/05-multi-channel-64ch.jpg" alt="Multi-ADS1299 shared SPI with independent chip selects scaling to 64 channels" width="100%">
</p>

For 16-, 32-, and 64-channel amplifiers, the default topology uses a shared `SCLK`/`MOSI`/`MISO` bus with an independent `CS` per ADS1299 (`ads1299_group_read_frames_continuous`), a fanned-out 2.048 MHz `CLK`, and a tied `START` pin. See [`docs/PRODUCT_SELECTION_GUIDE.md`](docs/PRODUCT_SELECTION_GUIDE.md) and [`docs/MULTI_ADS1299_SPI_ARCHITECTURE.md`](docs/MULTI_ADS1299_SPI_ARCHITECTURE.md).

---

## Canonical 49-Byte Packet & Transports

<p align="center">
  <img src="assets/images/cartoon/07-packet-transport.jpg" alt="49-byte CRC-16 packet layout and 6 transport backends" width="100%">
</p>

| Offset | Size | Field | Description |
|---:|---:|---|---|
| `0..1` | 2 B | `SYNC` | `0xA5`, `0x5A` |
| `2` | 1 B | `VERSION` | Protocol version (`0x00`) |
| `3` | 1 B | `FLAGS` | `[2:0]` device index, `[5:3]` device count - 1, `[6]` FIFO overflow, `[7]` alert/LOFF |
| `4..7` | 4 B | `SEQUENCE` | Little-endian `uint32` sample counter |
| `8..11` | 4 B | `TIMESTAMP_US` | Little-endian `uint32` microsecond timestamp |
| `12..14` | 3 B | `STATUS` | Raw 24-bit ADS1299 status word (`0xC0` nibble + `LOFF_STATP` + `LOFF_STATN` + `GPIO[4:1]`) |
| `15..46` | 32 B | `CHANNELS` | 8 × little-endian `int32` sign-extended 24-bit samples |
| `47..48` | 2 B | `CRC16` | Little-endian CRC-16/IBM-3740 (`0x1021`, init `0xFFFF`) over bytes `2..46` |

---

## EEG Analysis, Multi-Paradigm BCI & Web PWA

<p align="center">
  <img src="assets/images/cartoon/06-eeg-bci-lab.jpg" alt="EEG analysis in Python, MATLAB, R and SSVEP, P300, Motor Imagery BCI" width="100%">
</p>

- **EEG Analysis ([`eeg_analysis/`](eeg_analysis/)):** Python (`ads1299_eeg`), MATLAB/Octave (`+ads1299eeg`), and R (`ads1299eeg`) covering `.bin`/`.csv` loading, CAR/bipolar rereferencing, notch/bandpass filtering, Welch PSD, bandpower (`δ`–`γ`), Klimesch `IAF`, `SEF95`, Hjorth parameters, Permutation & Sample Entropy, ERP averaging, Coherence, PLV, `iCoh`, `wPLI`, and automated quality grading.
- **BCI ([`bci/`](bci/)):** SSVEP (`CCA`, `FBCCA`, `TRCA`, `EnsembleTRCA`, online sliding-window stream), Motor Imagery (CAR-safe regularized `CSP`, `FilterBankCSP`, `ERD/ERS`, Riemannian Log-Euclidean), P300 (`xDAWN` spatial filter), multi-class `RegularizedLDA` with direct C11 weight export, and Wolpaw ITR / Cohen's $\kappa$ metrics.
- **Web PWA & Cross-Device ([`integrations/`](integrations/)):** Zero-build [`web_pwa/`](integrations/mobile/web_pwa/) oscilloscope with built-in 250 SPS simulator, offline `.bin` drag-and-drop CRC-16 replay, 256-pt Hann FFT & bandpower bars, 10-20 `LOFF` head map, Okabe-Ito colorblind-safe palette, plus WebSocket gateway and MQTT/BLE/XR/Ear-EEG reference bridges.

<p align="center">
  <img src="assets/images/cartoon/08-cross-device-ci.jpg" alt="Cross-device ecosystem and CI verification coverage" width="100%">
</p>

| Label | Meaning |
|---|---|
| `Planned` | Directory structure, port contract, and host-verified demo; target SDK build pending |
| `Reference` | Vendor-neutral RTL or reference integration with simulation/host verification |
| `Compiles` | Clean build verified with the documented vendor toolchain |
| `Bench-tested` | Verified on real ADS1299 hardware (ID, internal test, input short, frames) |
| `24h-tested` | Continuous 24-hour capture verified with loss and CRC statistics |

---

## Maintainers & Collaboration

Contributions from embedded, FPGA, analog AFE, neuroscience, and BCI engineers are welcome; see [`CONTRIBUTING.md`](CONTRIBUTING.md).

### Doctoral Supervisor
- **Prof. Dongchuan Yu** — University Professor, Doctoral Supervisor. Interdisciplinary work across Biomedical Engineering, Medicine, Medical Devices, Chemistry, Physiology, and Pathology.

### Author
- **Guoyu Yu** — PhD Candidate in Biomedical Engineering / Medical Sciences, School of Medical Frontier Interdisciplinary Studies, Zhengzhou University (formerly Academy of Medical Sciences of Zhengzhou University).
- **Research & Engineering Focus:** Clinical small-sample tabular ML (LightGBM, XGBoost, CatBoost, TabPFN), analog front-end circuit design, embedded firmware, software systems, 3D mechanical design, clinical medicine, and pathology.

For technical questions, please open a GitHub Issue. For academic or engineering collaboration:
- **Gmail:** yuguoyu520@gmail.com
- **Email:** yuguoyu123456@126.com

---

## Intended Use & License

Released 100% free and open-source under the [MIT License](LICENSE) for **research, education, and engineering prototyping**. Not a certified medical device or clinical diagnostic system.
