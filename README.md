<p align="center">
  <img src="assets/images/cartoon/01-hero.jpg" alt="ADS1299-Core-SDK — Open-Source Full-Stack EEG & BCI Toolkit" width="100%">
</p>

<h1 align="center">🧠 ADS1299-Core-SDK</h1>

<p align="center">
  <strong>One Portable ADS1299 Core · 210 MCUs & RISC-V · 25 FPGAs · 6 Linux SBCs · 6 Transports · Python / MATLAB / R EEG & BCI</strong>
</p>

<p align="center">
  <a href="https://github.com/yuguoyu123456/ADS1299-Core-SDK/actions/workflows/core-ci.yml"><img src="https://github.com/yuguoyu123456/ADS1299-Core-SDK/actions/workflows/core-ci.yml/badge.svg" alt="core-ci"></a>
  <a href="firmware/mcu/"><img src="https://img.shields.io/badge/MCUs_%26_RISC--V-210_Targets-2563EB?style=flat-square" alt="210 MCUs and RISC-V"></a>
  <a href="firmware/fpga/"><img src="https://img.shields.io/badge/FPGAs-25_Verilog_Targets-0D9488?style=flat-square" alt="25 FPGAs"></a>
  <a href="firmware/linux_compute/"><img src="https://img.shields.io/badge/Linux_SBCs-6_Rockchip_SoCs-EA580C?style=flat-square" alt="6 Rockchip Linux SBCs"></a>
  <a href="tests/validate_all_full_demos.py"><img src="https://img.shields.io/badge/Verified_Demos-241_End--to--End-16A34A?style=flat-square" alt="241 End-to-End Demos"></a>
  <a href="eeg_analysis/"><img src="https://img.shields.io/badge/EEG_%26_BCI-Python_%7C_MATLAB_%7C_R-7C3AED?style=flat-square" alt="Python MATLAB R"></a>
</p>

<p align="center">
  <a href="#-try-it-in-10-seconds-no-hardware-required">⚡ 10-Second Quickstart</a> ·
  <a href="getting_started/">📖 Getting Started</a> ·
  <a href="firmware/mcu/">🧩 210 MCUs</a> ·
  <a href="firmware/fpga/">⚡ 25 FPGAs</a> ·
  <a href="firmware/transport/">🚀 6 Transports</a> ·
  <a href="eeg_analysis/">📊 EEG Analysis</a> ·
  <a href="bci/">🤖 BCI Paradigms</a> ·
  <a href="docs/SUPPORT_MATRIX.md">✅ Support Matrix</a>
</p>

---

**ADS1299-Core-SDK** is an open-source **full-stack EEG acquisition, signal processing, and Brain-Computer Interface (BCI)** toolkit built around the **TI ADS1299 analog front-end**.

Instead of stitching together five incompatible snippets from five different repos, you get **one clean, strictly layered stack** from **electrodes & SPI registers → 241 embedded/FPGA/Linux demos → unified 49-byte CRC-16 packet stream → PC/Mobile/XR tools → Python / MATLAB / R EEG analysis → SSVEP / Motor Imagery / P300 BCI**.

> **Honest engineering promise:** Every directory clearly distinguishes **host-simulated / CI-verified demos**, **target-toolchain `Compiles` builds**, and **physical `Bench-tested` hardware evidence**—never guessing pins or hiding register magic numbers.

---

## ⚡ Try It in 10 Seconds (No Hardware Required!)

Every single one of our **210 MCUs**, **25 FPGAs**, and **6 Rockchip Linux SBCs** ships with a complete, runnable end-to-end demo:

```bash
# 1. Clone the repository
git clone https://github.com/yuguoyu123456/ADS1299-Core-SDK.git
cd ADS1299-Core-SDK

# 2. Generate a synthetic 8-channel 250-SPS alpha-wave ADS1299 recording & verify CRC-16 packets
python3 datasets/eeg/generate_synthetic_ads1299_dataset.py --paradigm alpha --seconds 4 --out-prefix /tmp/alpha
python3 pc_tools/python/packet_replay.py /tmp/alpha.bin --summary

# 3. Compile & execute ALL 241 end-to-end demos (210 MCUs + 25 FPGA Verilog sims + 6 Rockchip Linux CLI demos)
python3 tests/validate_all_full_demos.py
```

---

## 🧭 Start Here — Where Should I Click?

| I want to... | Go straight here |
|---|---|
| 🚀 Learn ADS1299 step by step from zero | [`getting_started/`](getting_started/) |
| 🔌 Design / wire an 8–64 channel ADS1299 board | [`hardware/`](hardware/) (`ads1299_core_module/`, `multi_ads1299/`, `accessories/`) |
| 🧩 Use STM32 / ESP32 / GD32 / CH32V / HPMicro / RP2040 / NXP / TI / Nordic / etc. | [`firmware/mcu/`](firmware/mcu/) (**210 targets**, every chip has `examples/*_full_demo.c`) |
| ⚡ Use Xilinx / Intel / Lattice / Pango / Gowin / Anlogic / Fudan / CME FPGA | [`firmware/fpga/`](firmware/fpga/) (**25 Verilog targets**, RTL + 49B UART packetizer demo) |
| 🐧 Run on Rockchip Linux SBCs (`RK3288` ~ `RK3588`) | [`firmware/linux_compute/`](firmware/linux_compute/) (**6 SoCs**, CLI demo + contract tests) |
| 💎 Reuse the portable C ADS1299 core driver | [`firmware/core_driver/ads1299/`](firmware/core_driver/ads1299/) |
| 🚂 Stream 49-byte CRC packets over UART / USB / BLE / Wi-Fi / Ethernet / LSL | [`firmware/transport/`](firmware/transport/) |
| 💻 Receive, replay, verify CRC, record CSV, or live-plot on PC | [`pc_tools/`](pc_tools/) |
| 🧪 Generate synthetic EEG/BCI fixtures or browse public datasets | [`datasets/`](datasets/) |
| 📊 Filter EEG, compute Welch PSD, bandpower, ERP, Hjorth, coherence | [`eeg_analysis/`](eeg_analysis/) (**Python · MATLAB · R**) |
| 🤖 Build SSVEP (CCA/FBCCA/TRCA), Motor Imagery (CSP/ERD), or P300 BCI | [`bci/`](bci/) |
| 📱 Connect to Mobile, Desktop, Watches, Ear-EEG, XR Glasses, Smart Home | [`integrations/`](integrations/) |
| 🗺️ Browse full ranked catalogs (1–100, 101–200, Domestic Popular) | [`ECOSYSTEM_100.md`](firmware/ECOSYSTEM_100.md) · [`ECOSYSTEM_101_200.md`](firmware/mcu/ECOSYSTEM_101_200.md) · [`catalog_china_popular.json`](firmware/mcu/catalog_china_popular.json) |

---

## 🗺️ Hardware Bring-Up Adventure (5 Steps to First EEG)

<p align="center">
  <img src="assets/images/cartoon/02-bringup-adventure.jpg" alt="5-Step ADS1299 Hardware Bring-Up Adventure" width="100%">
</p>

Every MCU target follows the same progressive, fail-closed bring-up discipline:
1. **Wire & Power** — verify `AVDD`/`AVSS`/`DVDD`/`VCAP1` rails and configure SPI Mode 1 (`CPOL=0, CPHA=1`), MSB-first, software `CS`.
2. **Probe ID (`probe_id.c`)** — hardware reset → `SDATAC` → read `ID` register (`0x3E` / `0x3D` / `0x3C`) to auto-detect ADS1299-8/-6/-4.
3. **Internal Test Wave (`internal_test.c`)** — confirm internal square-wave amplitude across all channels with zero electrode wiring.
4. **Input-Short Noise Check (`input_short.c`)** — verify input-referred baseline noise floor before touching real electrodes.
5. **Live 250-SPS EEG & Streaming (`eeg_250sps.c`, `stream_bounded.c`, `*_full_demo.c`)** — capture into a bounded ring buffer and stream 49-byte CRC-16 packets cleanly.

---

## 🏗️ Full-Stack System Architecture

<p align="center">
  <img src="assets/images/cartoon/03-fullstack-architecture.jpg" alt="Open-Source Full-Stack EEG & BCI System Architecture" width="100%">
</p>

```mermaid
flowchart LR
    A["🧠 Electrodes & Cap"] --> B["💎 ADS1299 AFE<br/>(8–64 CH, 24-bit)"]
    B --> C["⚙️ Core Driver & Port<br/>210 MCUs · 25 FPGAs · 6 Linux SBCs"]
    C --> D["🚂 49-Byte CRC-16 Packet<br/>UART · USB · BLE · Wi-Fi · Eth · LSL"]
    D --> E["💻 PC / Mobile / XR / Edge<br/>pc_tools · integrations"]
    E --> F["📊 EEG Analysis<br/>Python · MATLAB · R"]
    F --> G["🤖 BCI Paradigms<br/>SSVEP · Motor Imagery · P300"]
```

### Clean Repository Structure

```text
ADS1299-Core-SDK/
├── getting_started/            # 10-second host quickstart & beginner learning path
├── hardware/                   # Single-chip module specs, 16/32/64CH multi-SPI, safety isolation
├── firmware/
│   ├── core_driver/ads1299/    # Controller-independent ADS1299-4/6/8 C driver (single source of truth)
│   ├── common/data_packet/     # Canonical 49-byte CRC-16/CCITT packet encoder & decoder
│   ├── transport/              # UART, USB, BLE, Wi-Fi, Ethernet C adapters + Python LSL bridge
│   ├── mcu/                    # 210 MCU & RISC-V targets (every chip has examples/*_full_demo.c)
│   ├── fpga/                   # 25 FPGA targets (shared RTL + 49B UART packetizer demo + Verilog TB)
│   └── linux_compute/          # 6 Rockchip Linux SBCs (RK3288 ~ RK3588) CLI demos & tests
├── pc_tools/                   # Packet decoder, offline CRC replay/stats CLI, serial recorder & live plot
├── datasets/                   # Synthetic EEG/BCI .bin/.csv generator & public benchmark catalog
├── eeg_analysis/               # Python, MATLAB/Octave, and R EEG processing packages with unit tests
├── bci/                        # SSVEP (CCA/FBCCA/TRCA), Motor Imagery (CSP/ERD), P300 & online ring buffer
├── integrations/               # Android, Apple, Linux gateway, Web PWA, wearables, XR, smart-home
├── brain_regions/              # Brodmann areas, 10-20/10-10 electrode systems & cortex mapping
├── pcb_products/               # Hardware release policy, safety notices & templates
├── bme_bci_student_foundation/ # Biomedical engineering & BCI student-support initiative
├── docs/                       # Support matrix, bring-up guides, multi-ADS1299 SPI spec & maintenance logs
├── tests/                      # C core/transport tests, Python tests, FPGA sims, 241-demo runner
└── tools/                      # Reproducible ecosystem & demo generators
```

---

## 🧩 One ADS1299 Core, 241 Hardware Targets

<p align="center">
  <img src="assets/images/cartoon/04-hardware-targets-241.jpg" alt="One ADS1299 Core, 241 Hardware Targets: 210 MCUs & RISC-V, 25 FPGAs, 6 Linux SBCs" width="100%">
</p>

| Track | Count | Highlights & Included Code |
|---|---:|---|
| **MCUs & RISC-V** ([`firmware/mcu/`](firmware/mcu/)) | **210** | Global + domestic leaders: **STM32 · ESP32 · GD32 · WCH CH32V/CH58x/CH59x · HPMicro HPM5300/6200/6750 · RP2040/RP2350 · NXP i.MX RT/MCX/LPC · TI MSPM0/SimpleLink/TM4C/C2000 · Nordic nRF52/53/54/91 · Renesas RA/RX · Microchip SAM/PIC/AVR · Infineon · Silicon Labs · Artery · Geehy · HDSC · MindMotion · Nationstech · Nuvoton · Puya · WHXY CW32 · AirM2M · STC AI8051U · WinnerMicro W801 · Ambiq · Bouffalo · Milk-V · Kendryte K230**. Every chip includes a full 6-stage `examples/*_full_demo.c`! |
| **FPGAs** ([`firmware/fpga/`](firmware/fpga/)) | **25** | **15 ranked (71–85)** + **10 popular domestic FPGAs**: **AMD/Xilinx · Intel/Altera · Lattice · Microchip PolarFire · Pango Micro (紫光同创 PGL22G/PGL50H/PG2L100H) · Gowin (高云 GW1N/GW1NSR/GW2A/GW5A) · Anlogic (安路 EG4/EF2/PH1A) · Fudan Micro (复旦微 FMQL/JFM7K) · CME Jingwei (京微齐力 HME-M7) · Tang · Efinix**. All 25 include shared SPI Mode-1 RTL + top-level hardware CRC-16 49-byte UART demo (`ads1299_fpga_demo_top.v`) verified in Icarus Verilog. |
| **Linux Compute SBCs** ([`firmware/linux_compute/`](firmware/linux_compute/)) | **6** | **Rockchip `RK3288`, `RK3399`, `RK3566`, `RK3568`, `RK3576`, `RK3588`** with `spidev` + `gpiochip` userspace port, `board_config.h` contract tests, and full CLI acquisition/CSV/simulation demo (`ads1299_linux_demo.c`). |

> **Strict 3-layer separation:** ADS1299 registers, BIAS, lead-off, SRB, test signals, and 24-bit decoding live **only** in [`firmware/core_driver/ads1299/`](firmware/core_driver/ads1299/). MCU ports and FPGA RTL never duplicate ADS1299 register policy.

---

## 🔌 Scaling from 8 to 64 Channels (Multi-ADS1299 SPI)

<p align="center">
  <img src="assets/images/cartoon/05-multi-channel-64ch.jpg" alt="Scaling from 8 to 64 Channels with Shared SPI and Independent CS" width="100%">
</p>

For **16 / 32 / 64-channel** systems, the repository's default architecture is **shared SPI (`SCLK / MOSI / MISO`) with one independent `CS` per ADS1299**, synchronized via a common `2.048 MHz CLK` and tied `START` line. That gives independent register readback, clean fault isolation, and straightforward scaling from 1 to 8 converters.

See [`hardware/multi_ads1299/`](hardware/multi_ads1299/) and [`docs/MULTI_ADS1299_SPI_ARCHITECTURE.md`](docs/MULTI_ADS1299_SPI_ARCHITECTURE.md).

---

## 🚂 Unified 49-Byte Packet & 6 Transport Backends

<p align="center">
  <img src="assets/images/cartoon/07-packet-transport.jpg" alt="Unified 49-Byte CRC-16 Packet and 6 Transport Backends" width="100%">
</p>

Every MCU, FPGA, and Linux SBC speaks the **exact same 49-byte canonical packet** (`0xA5 0x5A` sync + version/flags + 32-bit sequence + 32-bit `timestamp_us` + 3-byte ADS1299 status + 8 × 32-bit signed channels + CRC-16/CCITT-FALSE):

- **Firmware packet encoder**: [`firmware/common/data_packet/`](firmware/common/data_packet/)
- **6 Transport backends**: [`firmware/transport/`](firmware/transport/) — `UART`, `USB` (FS 64B / HS 512B), `BLE` (`ATT_MTU - 3` chunking), `Wi-Fi`, `Ethernet`, and Python **LSL (`Lab Streaming Layer`)** bridge (`lsl/ads1299_lsl_bridge.py`)
- **PC host tools**: [`pc_tools/`](pc_tools/) — `packet_replay.py` (offline CRC verifier, µV RMS/pp stats & CSV export), `serial_reader.py`, `record_csv.py`, `live_plot.py`

---

## 📊 EEG Signal Analysis & 🤖 BCI Paradigms

<p align="center">
  <img src="assets/images/cartoon/06-eeg-bci-lab.jpg" alt="EEG Signal Analysis in Python, MATLAB, R and SSVEP, P300, Motor Imagery BCI" width="100%">
</p>

- **EEG Analysis ([`eeg_analysis/`](eeg_analysis/))** — readable, tested packages in **Python**, **MATLAB / GNU Octave**, and **R**: rereferencing (CAR), notch & bandpass filtering, Welch PSD, delta/theta/alpha/beta/gamma bandpower, alpha peak detection, Hjorth parameters, epoching, ERP averaging, coherence, and quality reports.
- **BCI Paradigms ([`bci/`](bci/))** — first-class implementations with automated tests:
  - **SSVEP**: CCA, FBCCA, TRCA, harmonic spectral tools & online sliding-window recognition (`bci/ssvep/`)
  - **Motor Imagery**: CSP, ERD/ERS, LDA & Riemannian Log-Euclidean baselines (`bci/motor_imagery/`, `bci/common_methods/`)
  - **P300**: ERP extraction, amplitude/latency & online ring-buffer pipelines (`bci/p300/`, `bci/online/`)
- **Datasets ([`datasets/`](datasets/))** — built-in zero-dependency synthetic EEG/BCI dataset generator (`alpha`, `ssvep`, `p300`, `mi`, `test_signal`) plus curated external benchmark catalog.

---

## 🌍 Beyond the PC: Cross-Device Ecosystem & CI Quality

<p align="center">
  <img src="assets/images/cartoon/08-cross-device-ci.jpg" alt="Cross-Device Ecosystem and CI Verified Quality" width="100%">
</p>

- **Cross-Device Integrations ([`integrations/`](integrations/))**: Mobile (Android, iOS, HarmonyOS, Web PWA), Desktop OS (Windows, macOS, Linux), Smartwatches, Ear-EEG / Smart Audio, Smart Glasses / XR, Smart-Home Hubs (Home Assistant, MQTT, Node-RED), and Open Linux Edge Gateways.
- **Reproducible CI & Honest Validation ([`docs/SUPPORT_MATRIX.md`](docs/SUPPORT_MATRIX.md))**:
  - `tests/validate_all_full_demos.py` — compiles & executes **210 MCU full demos**, simulates **25 FPGA Verilog streaming demos**, and runs **6 Rockchip Linux CLI demos** (`241/241 PASS`).
  - `tests/validate_mcu_bindings.py` — compiles & executes **477 host contract tests** and **795 progressive examples** across 159 binding-enabled MCUs with `-Wall -Wextra -Werror`.
  - Dedicated vendor toolchain CI workflows for **STM32F4, STM32H7, ESP32/C2/C3/C5/H2/P4, RP2040/RP2350, nRF52/nRF53, GD32F450, CH32V307, Rockchip Linux, MATLAB/Octave, R, and Python**.

### Validation Labels

- **Planned** — structured port/binding/host-verified contract, target toolchain build pending.
- **Reference** — vendor-neutral RTL or reference integration with simulation/host verification.
- **Compiles** — clean build verified with the documented vendor toolchain.
- **Bench-tested** — verified on real ADS1299 silicon (ID, internal test, input-short, frames).
- **24h-tested** — continuous long-duration acquisition with loss/CRC statistics.

---

## 🤝 Contributing, Collaboration & Team

Firmware engineers, FPGA designers, biomedical engineers, neuroscientists, BCI researchers, educators, and students are warmly welcome! Please see [`CONTRIBUTING.md`](CONTRIBUTING.md).

If this project helps your research, course, or hardware build, please consider giving it a ⭐ **Star** so more EEG/BCI builders can find it!

### Doctoral Supervisor

- **Professor:** Prof. Dongchuan Yu
- **Roles:** University Professor · Doctoral Supervisor · Internationally recognized interdisciplinary scholar
- **Experience:** Extensive experience in higher education and clinical practice
- **Interdisciplinary expertise:** Biomedical Engineering · Medicine · Medical Devices · Chemistry · Physiology · Pathology

### Author

- **Name:** Guoyu Yu
- **Status:** PhD Candidate in Biomedical Engineering / Medical Sciences
- **Affiliation:** School of Medical Frontier Interdisciplinary Studies, Zhengzhou University (formerly Academy of Medical Sciences of Zhengzhou University)
- **Research Focus:** Clinical small-sample machine learning and tabular data modeling, including gradient boosting models (LightGBM, XGBoost, CatBoost) and tabular foundation models (e.g., TabPFN).
- **Core Strengths:** Analog Front-End (AFE) circuit design · chip-level/embedded programming · software system development · 3D mechanical and structural design · clinical medicine · pathology.

For public technical questions, GitHub Issues are preferred. For academic/engineering collaboration or professional inquiries:

- **Gmail:** yuguoyu520@gmail.com
- **Email:** yuguoyu123456@126.com

---

## 🎓 Biomedical Engineering & BCI Student Support Initiative

Beyond the technical platform, **ADS1299-Core-SDK** supports an independent student-support initiative for **biomedical engineering, BCI, open hardware, and open science**—helping students and early-career researchers access practical EEG/BCI engineering resources, reference designs, and educational guides.

See **[`bme_bci_student_foundation/`](bme_bci_student_foundation/)** for mission, governance, application templates, transparency reports, and SDG alignment.

---

## ⚠️ Intended Use

This repository is intended for **research, education, prototyping, and engineering development**. It is **not**, by itself, a certified medical device, diagnostic system, or clinically validated software stack.

> **Social preview artwork:** [`assets/images/social-preview.jpg`](assets/images/social-preview.jpg)
