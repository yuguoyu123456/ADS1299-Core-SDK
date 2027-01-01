<p align="center">
  <img src="assets/images/cartoon/01-hero.jpg" alt="ADS1299-Core-SDK overview" width="100%">
</p>

<h1 align="center">ADS1299-Core-SDK</h1>

<p align="center">
  Open-source EEG acquisition, signal processing, and BCI toolkit built around the TI ADS1299 analog front-end.
</p>

<p align="center">
  <a href="https://github.com/yuguoyu123456/ADS1299-Core-SDK/actions/workflows/core-ci.yml"><img src="https://github.com/yuguoyu123456/ADS1299-Core-SDK/actions/workflows/core-ci.yml/badge.svg" alt="core-ci"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-MIT-blue.svg?style=flat-square" alt="MIT License"></a>
  <a href="firmware/mcu/"><img src="https://img.shields.io/badge/MCU_%2F_RISC--V-210_targets-2563EB?style=flat-square" alt="210 MCU and RISC-V targets"></a>
  <a href="firmware/fpga/"><img src="https://img.shields.io/badge/FPGA-25_Verilog_targets-0D9488?style=flat-square" alt="25 FPGA targets"></a>
  <a href="firmware/linux_compute/"><img src="https://img.shields.io/badge/Linux_SBC-6_Rockchip_SoCs-EA580C?style=flat-square" alt="6 Rockchip Linux SoCs"></a>
  <a href="eeg_analysis/"><img src="https://img.shields.io/badge/Analysis-Python_%7C_MATLAB_%7C_R-7C3AED?style=flat-square" alt="Python MATLAB R"></a>
</p>

<p align="center">
  <strong>English</strong> | <a href="README_CN.md">简体中文</a>
</p>

<p align="center">
  <a href="#quick-start">Quick Start</a> ·
  <a href="getting_started/">Getting Started</a> ·
  <a href="firmware/mcu/">MCU & RISC-V</a> ·
  <a href="firmware/fpga/">FPGA RTL</a> ·
  <a href="firmware/transport/">Transports</a> ·
  <a href="eeg_analysis/">EEG Analysis</a> ·
  <a href="bci/">BCI</a> ·
  <a href="docs/SUPPORT_MATRIX.md">Support Matrix</a>
</p>

---

**ADS1299-Core-SDK** puts the entire ADS1299 EEG/BCI development stack in one repository: a portable C11 core driver, board-level bindings across 210 MCU/RISC-V targets, vendor-neutral Verilog RTL for 25 FPGA families, Linux `spidev`/`gpiochip` userspace tools for 6 Rockchip SoCs, a unified 49-byte CRC-16 packet format over 6 transports, PC replay/plotting tools, and EEG/BCI algorithms in Python, MATLAB/Octave, and R.

Implementation maturity differs across platforms. Host-simulated builds, vendor-toolchain `Compiles` checks, and physical `Bench-tested` hardware results are tracked separately in [`docs/SUPPORT_MATRIX.md`](docs/SUPPORT_MATRIX.md).

---

## Quick Start

You can verify the packet tools and run all 241 end-to-end demos (using the built-in ADS1299-8 SPI Mode-1 simulator and Icarus Verilog) without connecting hardware:

```bash
git clone https://github.com/yuguoyu123456/ADS1299-Core-SDK.git
cd ADS1299-Core-SDK

# Generate a 4-second 8-channel 250 SPS synthetic alpha recording and check CRC-16 & uV stats
python3 datasets/eeg/generate_synthetic_ads1299_dataset.py --paradigm alpha --seconds 4 --out-prefix /tmp/alpha
python3 pc_tools/python/packet_replay.py /tmp/alpha.bin --summary

# Compile and run all 210 MCU demos, 25 FPGA Verilog sims, and 6 Rockchip Linux CLI demos
python3 tests/validate_all_full_demos.py
```

---

## Directory Index

| Area | Path | Contents |
|---|---|---|
| First-time guide | [`getting_started/`](getting_started/) | Bring-up sequence from SPI probe to first EEG recording |
| Hardware reference | [`hardware/`](hardware/) | Single-chip module checklist, 16–64CH multi-SPI topology, safety isolation |
| Core C driver | [`firmware/core_driver/ads1299/`](firmware/core_driver/ads1299/) | Shared ADS1299-4/6/8 register, command, BIAS, lead-off, and frame API |
| MCU & RISC-V | [`firmware/mcu/`](firmware/mcu/) | 210 targets; each includes `ads1299_port/`, board config/binding, and `examples/*_full_demo.c` |
| FPGA RTL | [`firmware/fpga/`](firmware/fpga/) | 25 packages; Mode-1 SPI master, frame parser, CRC-16 UART top-level, Verilog testbenches |
| Linux SBC | [`firmware/linux_compute/`](firmware/linux_compute/) | 6 Rockchip SoCs (`RK3288`–`RK3588`) `spidev` + `gpiochip` port and CLI demo |
| Packet & transport | [`firmware/common/`](firmware/common/), [`firmware/transport/`](firmware/transport/) | 49-byte CRC-16 packet encoder plus UART, USB, BLE, Wi-Fi, Ethernet, and LSL adapters |
| PC utilities | [`pc_tools/`](pc_tools/) | `packet.py`, `packet_replay.py`, serial reader, CSV recorder, live plot |
| Datasets | [`datasets/`](datasets/) | Synthetic `.bin`/`.csv` generator and external EEG/BCI dataset index |
| EEG analysis | [`eeg_analysis/`](eeg_analysis/) | Filtering, Welch PSD, bandpower, Hjorth, ERP, coherence in Python, MATLAB, and R |
| BCI pipelines | [`bci/`](bci/) | SSVEP (CCA/FBCCA/TRCA), Motor Imagery (CSP/ERD/ERS), P300, online ring buffer |
| Cross-device | [`integrations/`](integrations/) | Mobile, desktop, Web PWA, Linux gateway, wearables, XR, and smart-home notes |
| Anatomy & montage | [`brain_regions/`](brain_regions/) | Brodmann areas, 10-20 / 10-10 electrode systems, cortex mapping |
| Docs & tests | [`docs/`](docs/), [`tests/`](tests/), [`tools/`](tools/) | Support matrix, multi-SPI spec, C/Python/Verilog test runners, catalog generators |

---

## Bring-Up Sequence

<p align="center">
  <img src="assets/images/cartoon/02-bringup-adventure.jpg" alt="Five-step ADS1299 hardware bring-up sequence" width="100%">
</p>

Each MCU target follows a fixed five-step bring-up order so wiring, SPI timing, and analog noise issues are isolated early:

| Step | Example file | What it verifies |
|---:|---|---|
| 1 | `board/board_ads1299_config.h` | Power rails, pin assignments, SPI Mode 1 (`CPOL=0, CPHA=1`), MSB-first, software `CS` |
| 2 | `examples/probe_id.c` | Hardware reset, `SDATAC`, and `ID` register readback (`0x3E` / `0x3D` / `0x3C`) |
| 3 | `examples/internal_test.c` | Internal square-wave test signal across all active channels (Gain=24) |
| 4 | `examples/input_short.c` | Shorted-input baseline noise check before connecting electrodes |
| 5 | `examples/eeg_250sps.c`, `examples/stream_bounded.c`, `examples/*_full_demo.c` | 250 SPS acquisition, ring-buffer decoupling, and 49-byte CRC-16 packet output |

---

## System Architecture

<p align="center">
  <img src="assets/images/cartoon/03-fullstack-architecture.jpg" alt="End-to-end ADS1299 EEG and BCI architecture" width="100%">
</p>

```mermaid
flowchart LR
    A["Electrodes / Cap"] --> B["ADS1299 AFE (8-64 CH, 24-bit)"]
    B --> C["Core Driver + Port\n210 MCUs / 25 FPGAs / 6 Linux SBCs"]
    C --> D["49-Byte CRC-16 Packet\nUART / USB / BLE / Wi-Fi / Eth / LSL"]
    D --> E["Host Tools & Edge\npc_tools / integrations"]
    E --> F["EEG Analysis\nPython / MATLAB / R"]
    F --> G["BCI\nSSVEP / Motor Imagery / P300"]
```

All ADS1299 register definitions, channel/BIAS/SRB/lead-off helpers, and 24-bit two's-complement decoding live strictly inside [`firmware/core_driver/ads1299/`](firmware/core_driver/ads1299/). MCU ports only implement SPI transfer, GPIO write/read, and microsecond delay callbacks; FPGA RTL transports bytes and parses frames without embedding ADS1299 register policy.

---

## Hardware Targets (210 MCUs, 25 FPGAs, 6 Linux SBCs)

<p align="center">
  <img src="assets/images/cartoon/04-hardware-targets-241.jpg" alt="210 MCUs and RISC-V, 25 FPGAs, and 6 Rockchip Linux SBCs sharing one ADS1299 core" width="100%">
</p>

- **MCU & RISC-V (`firmware/mcu/`, 210 targets):** 85 ranked packages ([`catalog.json`](firmware/mcu/catalog.json)), 100 extended packages ([`catalog_101_200.json`](firmware/mcu/catalog_101_200.json)), and 25 popular domestic MCU/RISC-V targets ([`catalog_china_popular.json`](firmware/mcu/catalog_china_popular.json)). Covers STMicroelectronics (STM32/STM8), Espressif (ESP32/S3/C2/C3/C5/C6/H2/P4), NXP (i.MX RT/MCX/LPC/Kinetis), TI (MSPM0/SimpleLink/TM4C/MSP430/C2000), Nordic (nRF52/53/54/91), Raspberry Pi (RP2040/RP2350), Renesas (RA/RX/RL78/DA1469x), Microchip (SAM/PIC/AVR), Infineon, Silicon Labs, GigaDevice (GD32F/GD32VF), WCH (CH32V/CH32X/CH58x/CH59x), HPMicro (HPM5300/6200/6750), Artery, Geehy, HDSC, MindMotion, Nationstech, Nuvoton, Puya, WHXY CW32, AirM2M, STC AI8051U, WinnerMicro W801, Ambiq, Bouffalo Lab, Milk-V/Sophgo, and Kendryte K210/K230.
- **FPGA (`firmware/fpga/`, 25 targets):** 15 ranked packages (71–85) plus 10 domestic extensions ([`catalog_china_popular.json`](firmware/fpga/catalog_china_popular.json)) spanning AMD/Xilinx, Intel/Altera, Lattice, Microchip PolarFire, Pango Micro (`PGL22G`/`PGL50H`/`PG2L100H`), Gowin (`GW1N`/`GW1NSR`/`GW2A`/`GW5A`), Anlogic (`EG4`/`EF2`/`PH1A`), Fudan Micro (`FMQL`/`JFM7K`), CME Jingwei (`HME_M7`), Tang, and Efinix. Every package includes shared RTL, a self-checking RTL testbench, and `examples/ads1299_fpga_demo_top.v` (49-byte hardware CRC-16 UART streamer verified in Icarus Verilog).
- **Linux Compute (`firmware/linux_compute/Rockchip/`, 6 targets):** `RK3288`, `RK3399`, `RK3566`, `RK3568`, `RK3576`, and `RK3588` userspace `spidev`/`gpiochip` drivers, board-config contract tests, and CLI acquisition/simulation tool `ads1299_linux_demo.c`.

---

## Multi-Device Scaling (8 to 64 Channels)

<p align="center">
  <img src="assets/images/cartoon/05-multi-channel-64ch.jpg" alt="Multi-ADS1299 shared SPI with independent chip selects scaling to 64 channels" width="100%">
</p>

For 16-, 32-, and 64-channel boards, the default topology uses a shared `SCLK`/`MOSI`/`MISO` bus with an independent `CS` per ADS1299, a fanned-out 2.048 MHz `CLK`, and a tied `START` signal. This keeps per-chip register readback and fault isolation straightforward compared with hardware daisy-chaining. Details are in [`hardware/multi_ads1299/`](hardware/multi_ads1299/) and [`docs/MULTI_ADS1299_SPI_ARCHITECTURE.md`](docs/MULTI_ADS1299_SPI_ARCHITECTURE.md).

---

## Canonical 49-Byte Packet & Transports

<p align="center">
  <img src="assets/images/cartoon/07-packet-transport.jpg" alt="49-byte CRC-16 packet layout and 6 transport backends" width="100%">
</p>

| Offset | Size | Field | Description |
|---:|---:|---|---|
| `0..1` | 2 B | `SYNC` | `0xA5`, `0x5A` |
| `2` | 1 B | `VERSION` | Protocol version (`0x00`) |
| `3` | 1 B | `FLAGS` | Stream status / overflow bits |
| `4..7` | 4 B | `SEQUENCE` | Little-endian `uint32` sample counter |
| `8..11` | 4 B | `TIMESTAMP_US` | Little-endian `uint32` microsecond timestamp |
| `12..14` | 3 B | `STATUS` | Raw 24-bit ADS1299 status word (`0xC0` header + LOFF/GPIO) |
| `15..46` | 32 B | `CHANNELS` | 8 × little-endian `int32` sign-extended 24-bit samples |
| `47..48` | 2 B | `CRC16` | Little-endian CRC-16/CCITT-FALSE over bytes `2..46` |

- Packet codec: [`firmware/common/data_packet/`](firmware/common/data_packet/)
- Transport adapters: [`firmware/transport/`](firmware/transport/) (`uart/`, `usb/`, `ble/`, `wifi/`, `ethernet/`, and `lsl/ads1299_lsl_bridge.py`)
- Host utilities: [`pc_tools/python/`](pc_tools/python/) (`packet.py`, `packet_replay.py`, `serial_reader.py`, `record_csv.py`, `live_plot.py`)

---

## EEG Analysis & BCI

<p align="center">
  <img src="assets/images/cartoon/06-eeg-bci-lab.jpg" alt="EEG analysis in Python, MATLAB, R and SSVEP, P300, Motor Imagery BCI" width="100%">
</p>

- **EEG Analysis ([`eeg_analysis/`](eeg_analysis/)):** Python (`ads1299_eeg`), MATLAB/Octave (`+ads1299eeg`), and R (`ads1299eeg`) packages covering 24-bit scaling, CAR rereferencing, notch/bandpass filtering, Welch PSD, bandpower (delta–gamma), alpha peak, Hjorth parameters, epoching, ERP averaging, coherence, and signal quality checks.
- **BCI ([`bci/`](bci/)):** SSVEP (`ads1299_ssvep`: CCA, FBCCA, TRCA, online windowing), Motor Imagery (CSP, ERD/ERS, LDA, Riemannian Log-Euclidean baseline), P300 ERP baseline, and online ring buffers.
- **Datasets ([`datasets/`](datasets/)):** Offline synthetic generator (`generate_synthetic_ads1299_dataset.py`) for `alpha`, `ssvep`, `p300`, `mi`, and `test_signal`, plus links to public benchmarks (PhysioNet, Tsinghua SSVEP/BETA, BCI Competition IV, BNCI Horizon 2020).

---

## Cross-Device Integration & Verification

<p align="center">
  <img src="assets/images/cartoon/08-cross-device-ci.jpg" alt="Cross-device ecosystem and CI verification coverage" width="100%">
</p>

- **Device targets ([`integrations/`](integrations/)):** Mobile (Android, iOS, HarmonyOS, Web PWA), Desktop OS, Linux edge gateway (`open_edge_systems/linux_gateway/`), smartwatches, ear-EEG audio, XR glasses, and smart-home bridges (MQTT/Home Assistant/Node-RED).
- **Automated CI checks:**
  - `tests/validate_all_full_demos.py` — compiles and runs 210 MCU demos, simulates 25 FPGA Verilog streaming demos, and runs 6 Rockchip Linux CLI demos.
  - `tests/validate_mcu_bindings.py` — builds and runs 477 host contract tests and 795 progressive examples with `gcc -std=c11 -Wall -Wextra -Werror`.
  - Vendor-toolchain workflows for STM32F4/H7, ESP32/C2/C3/C5/H2/P4, RP2040/RP2350, nRF52/nRF53, GD32F450, CH32V307, Rockchip Linux, MATLAB/Octave, R, and Python.

| Label | Meaning |
|---|---|
| `Planned` | Directory structure, port contract, and host-verified demo; target SDK build pending |
| `Reference` | Vendor-neutral RTL or reference integration with simulation/host verification |
| `Compiles` | Clean build verified with the documented vendor toolchain |
| `Bench-tested` | Verified on real ADS1299 hardware (ID, internal test, input short, frames) |
| `24h-tested` | Continuous 24-hour capture verified with loss and CRC statistics |

---

## Maintainers & Collaboration

Contributions from embedded, FPGA, biomedical engineering, and BCI developers are welcome; see [`CONTRIBUTING.md`](CONTRIBUTING.md).

### Doctoral Supervisor
- **Prof. Dongchuan Yu** — University Professor, Doctoral Supervisor. Interdisciplinary work across Biomedical Engineering, Medicine, Medical Devices, Chemistry, Physiology, and Pathology.

### Author
- **Guoyu Yu** — PhD Candidate in Biomedical Engineering / Medical Sciences, School of Medical Frontier Interdisciplinary Studies, Zhengzhou University (formerly Academy of Medical Sciences of Zhengzhou University).
- **Research & Engineering Focus:** Clinical small-sample tabular ML (LightGBM, XGBoost, CatBoost, TabPFN), analog front-end circuit design, embedded firmware, software systems, 3D mechanical design, clinical medicine, and pathology.

For technical questions, please open a GitHub Issue. For academic or engineering collaboration:
- **Gmail:** yuguoyu520@gmail.com
- **Email:** yuguoyu123456@126.com

---

## Biomedical Engineering & BCI Student Support Initiative

This repository also documents an independent student-support initiative for biomedical engineering, BCI, and open hardware education. Details, governance notes, and templates are in [`bme_bci_student_foundation/`](bme_bci_student_foundation/).

## Intended Use & License

This project is released under the [MIT License](LICENSE) for **research, education, and engineering prototyping**. It is not a certified medical device or clinical diagnostic system.
