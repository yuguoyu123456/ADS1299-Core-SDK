<p align="center">
  <img src="assets/images/homepage/01-hero.svg" alt="Conceptual ADS1299 chip and project overview" width="100%">
</p>

# ADS1299-Core-SDK

> Open-source toolkit for EEG acquisition, signal processing and brain-computer interface (BCI) research.

**ADS1299-Core-SDK** is an open engineering, research and learning toolkit centered on the **ADS1299 analog front-end**. It brings together device-control examples, embedded acquisition firmware, host-side tools, EEG analysis workflows and BCI research examples in one repository.

The project is intended for students, researchers, embedded engineers, FPGA developers and educators exploring biosignal acquisition and BCI prototyping.

> **Project scope:** implementation and validation status vary by module. A roadmap item or directory is not, by itself, evidence of completed or verified support.

---

## Start here

If this is your first visit, open **[`getting_started/`](getting_started/)**.

You do not need to understand the repository architecture first. Choose what you want to do:

| I want to... | Go here |
|---|---|
| Learn ADS1299 from the beginning | [`getting_started/`](getting_started/) |
| Understand the hardware / 8–64 channel scaling | [`hardware/`](hardware/) |
| Use STM32 / ESP32 / RP2040 / another MCU | [`firmware/mcu/`](firmware/mcu/) |
| Study or reuse the common ADS1299 C driver | [`firmware/core_driver/ads1299/`](firmware/core_driver/ads1299/) |
| Use FPGA / Verilog RTL | [`firmware/fpga/`](firmware/fpga/) |
| Browse the ranked 1–100 ecosystem / 101–200 MCU extensions | [`firmware/ECOSYSTEM_100.md`](firmware/ECOSYSTEM_100.md) / [`firmware/mcu/ECOSYSTEM_101_200.md`](firmware/mcu/ECOSYSTEM_101_200.md) |
| Stream packets over UART/USB/BLE/network/LSL bridge | [`firmware/transport/`](firmware/transport/) |
| Receive, record or plot data on a PC | [`pc_tools/`](pc_tools/) |
| Connect ADS1299 to Android / Apple / Linux / wearables / XR / smart home | [`integrations/`](integrations/) |
| Learn EEG filtering, PSD, ERP or features | [`eeg_analysis/`](eeg_analysis/) |
| Build SSVEP / motor imagery / P300 BCI | [`bci/`](bci/) |
| Find validation rules and deeper engineering docs | [`docs/`](docs/) |
| Use public datasets with the examples | [`datasets/`](datasets/) |

<p align="center">
  <img src="assets/images/homepage/02-first-signal.svg" alt="First bench checks: connect, read device ID and verify the internal test signal" width="100%">
</p>

---

## Why this repository exists

Many ADS1299 repositories solve only one layer: one driver, one MCU, one board, one serial script, or one research demo.

**ADS1299-Core-SDK is being built as a full-stack ADS1299 ecosystem.**

<p align="center">
  <img src="assets/images/homepage/03-signal-path.svg" alt="Conceptual stack from acquisition and decoding through transport and analysis" width="100%">
</p>

```text
ADS1299 silicon / analog front end
               │
               ▼
Register + command driver
               │
               ▼
MCU / FPGA acquisition
               │
               ▼
8 / 16 / 32 / 64-channel systems
               │
               ▼
Common packet + transport layer
               │
     ┌─────────┼───────────┬───────────┬────────────┐
     ▼         ▼           ▼           ▼            ▼
   PC/Mac    Android     iOS/iPad    Wearables   Edge/Linux
     │         │           │           │            │
     ├─────────┴──────┬────┴───────────┴─────┬──────┘
     ▼                ▼                      ▼
Smart glasses/XR   Smart audio/ear-EEG   Smart-home hubs
     │                │                      │
     └────────────────┴──────────┬───────────┘
                                ▼
                    Python / MATLAB / R EEG
                                │
                                ▼
                 BCI: SSVEP / MI / P300 / Online
                                │
                                ▼
              Research / education / prototyping / products
```

The target experience is simple:

> **Clone it → build it → connect ADS1299 → read the device ID → verify the internal test signal → stream data → open it on the device you use → analyze EEG → continue into BCI.**

---

## What makes this project different

The ambition is not to be another ADS1299 code snippet. The repository is designed around **complete-stack coverage**:

| Layer | Project direction |
|---|---|
| ADS1299 device control | readable register/command APIs, BIAS, lead-off, SRB, test signal, GPIO, frame parsing |
| MCU ecosystem | complete per-board projects across major global MCU families |
| FPGA ecosystem | AMD/Xilinx, Intel/Altera and Lattice reference tracks |
| Multi-device acquisition | practical 16/32/64-channel standard SPI architecture with independent CS |
| Host tools | common packet decoding, recording, plotting and diagnostics |
| Device integration | Android, Apple platforms, Linux, watches, earbuds, glasses/XR, smart-home and edge systems |
| EEG analysis | Python, MATLAB and R learning/research workflows |
| BCI | SSVEP, motor imagery, P300, online pipelines and reusable classifiers |
| Education | beginner-first navigation from first SPI transaction to BCI experiments |
| Quality | CI builds, explicit validation labels, reproducible toolchains and hardware evidence |

This breadth is the project's competitive advantage: **the user should not need a different unrelated repository at every step of the ADS1299 → EEG → BCI chain.**

---

## Repository structure

The repository is organized by **what the user wants to accomplish**, not by obscure internal terminology.

```text
ADS1299-Core-SDK/
│
├── getting_started/          # beginner path: first connection to first EEG/BCI
├── hardware/                 # ADS1299 module, analog design, multi-device and 64-channel design
│
├── firmware/                 # all embedded acquisition code
│   ├── core_driver/          # controller-independent ADS1299 driver
│   ├── common/               # shared embedded utilities / packet encoder
│   ├── transport/            # host-link boundary; never ADS1299 register logic
│   ├── linux_compute/        # Linux compute-board / SBC integration planning
│   ├── mcu/                  # MCU/SoC/DSP port ecosystem and reference projects
│   └── fpga/                 # FPGA reference packages with Verilog RTL (.v) + testbenches
│
├── pc_tools/                 # host packet decoding, recording and visualization
│
├── integrations/             # phones, OSes, wearables, XR, smart audio, smart home, edge systems
│   ├── mobile/
│   ├── desktop_os/
│   ├── smart_watches/
│   ├── smart_audio/
│   ├── smart_glasses_xr/
│   ├── smart_home_hubs/
│   ├── open_edge_systems/
│   └── protocols/
│
├── eeg_analysis/             # EEG analysis in Python / MATLAB / R
├── brain_regions/            # brain-region, EEG electrode and cortex-mapping references
├── bci/                      # SSVEP / motor imagery / P300 BCI
├── datasets/                 # dataset notes and preparation scripts
├── pcb_products/             # public ADS1299 PCB hardware and product releases
├── bme_bci_student_foundation/ # biomedical engineering / BCI student-support initiative
├── docs/                     # engineering documentation and validation
├── tests/                    # automated tests
├── tools/                    # ecosystem maintenance and generation scripts
└── .github/                  # CI, issue templates and project automation
```

### One MCU family = one maintained port package

MCU support is organized by global ecosystem priority under
[`firmware/mcu/`](firmware/mcu/). Every visible target contains platform
metadata, capabilities, a hardware-only SPI/GPIO/DRDY adapter, a minimal Core
API example, pin map, integration guide, version record, tests and an honest
validation state. Vendor SDKs, startup files, linker scripts and generated IDE
content remain external dependencies.

Reference entry points:

- **STMicroelectronics** → `firmware/mcu/01_STMicroelectronics/STM32F407/`
- **Espressif** → `firmware/mcu/02_Espressif/ESP32S3/`
- **NXP** → `firmware/mcu/03_NXP/MIMXRT1062/`
- **Nordic** → `firmware/mcu/07_Nordic/nRF52840/`
- **Raspberry Pi** → `firmware/mcu/10_RaspberryPi/RP2040/`

---

## ADS1299 device layer

<p align="center">
  <img src="assets/images/homepage/04-device-driver.svg" alt="Portable C driver operations and platform callbacks" width="100%">
</p>

The portable C driver is located at:

**[`firmware/core_driver/ads1299/`](firmware/core_driver/ads1299/)**

The driver is intended to cover the important ADS1299 programming model without forcing application code to manipulate unexplained magic numbers.

Major areas include:

- device reset and command control;
- register read/write and register dump;
- sample-rate configuration;
- per-channel gain, MUX, power and SRB2;
- SRB1;
- BIAS configuration;
- lead-off configuration and status;
- ADS1299 GPIO;
- internal calibration/test signal;
- input-short noise test;
- continuous and command-based frame acquisition;
- 24-bit two's-complement decoding;
- ADC-code to voltage / microvolt conversion helpers.

The current ADS1299 datasheet remains the electrical, timing and register authority.

---

## Multi-ADS1299 / 64-channel architecture

<p align="center">
  <img src="assets/images/homepage/05-multi-device.svg" alt="Reference SPI bus and separate chip selects for two devices" width="100%">
</p>

For 16/32/64-channel systems, the project-default architecture is **standard multi-device SPI with an independent chip-select for every ADS1299**, rather than making daisy-chain mode the normal design.

Typical shared signals:

- `SCLK`
- `DIN / MOSI`
- `DOUT / MISO`
- common clock where synchronized sampling is required
- synchronized `START` strategy

Each ADS1299 receives its own `CS` so every converter can be configured, inspected and isolated independently.

During development, keeping per-device `DRDY` observable is strongly encouraged when GPIO resources allow it.

See [`docs/MULTI_ADS1299_SPI_ARCHITECTURE.md`](docs/MULTI_ADS1299_SPI_ARCHITECTURE.md).

---

## Global MCU and FPGA roadmap

<p align="center">
  <img src="assets/images/homepage/06-mcu-fpga.svg" alt="MCU firmware and FPGA reference paths" width="100%">
</p>

The controller ecosystem targets representative projects for major global and domestic platforms such as:

**STM32 · GD32 · CH32 (RISC-V) · HPMicro (RISC-V) · ESP32 · nRF52/nRF53/nRF54 · RP2040/RP2350 · NXP · TI · Renesas · Infineon/PSoC · Silicon Labs · Microchip · HC32 · AT32 · MM32 · N32 · PY32 · APM32 · CW32 · AirM2M · STC · W801 · Ambiq · Bouffalo · AVR**

The MCU/RISC-V tree currently contains **210 target directories**: the original **85 ranked MCU/SoC/DSP packages** (`catalog.json`), **100 Planned 101–200 extensions** (`catalog_101_200.json`), and **25 popular domestic MCU/RISC-V extensions** (`catalog_china_popular.json`). Every single one of the 210 MCU directories includes a complete 6-stage end-to-end application demo (`examples/*_full_demo.c`) that can be compiled and executed immediately in host simulation mode (`-DADS1299_DEMO_HOST_SIMULATION`).

FPGA is a separate **25-package track**: **15 ranked packages (ranks 71–85)** plus **10 popular domestic FPGA extensions** (`firmware/fpga/catalog_china_popular.json`) covering **AMD/Xilinx, Intel FPGA, Lattice, Microchip PolarFire, Pango Micro (紫光同创), Gowin (高云), Anlogic (安路), Fudan Micro (复旦微), CME Jingwei (京微齐力), Tang, and Efinix** families. Each FPGA package provides the shared vendor-neutral SPI Mode-1 + 4/6/8-channel frame RTL, a self-checking RTL testbench, a complete top-level 49-byte CRC-16 UART streaming demo (`examples/ads1299_fpga_demo_top.v` + `ads1299_fpga_demo_tb.v`, simulated with Icarus Verilog), platform constraint template, and explicit validation record.

Linux compute boards (`firmware/linux_compute/Rockchip/`) cover **6 Rockchip SoC families** (`RK3288`, `RK3399`, `RK3566`, `RK3568`, `RK3576`, `RK3588`) with full CLI acquisition/export/simulation demos (`ads1299_linux_demo.c`) and board-config contract tests.

The roadmap is intentionally broad, but the repository distinguishes **host-verified / simulated demos** from **target-toolchain Compiles** and **physical Bench-tested support**.

### Validation labels

- **Planned** — roadmap only.
- **Compiles** — clean build verified with the documented toolchain.
- **Bench-tested** — verified on real ADS1299 hardware.
- **24h-tested** — long-duration acquisition verified.

See [`docs/SUPPORT_MATRIX.md`](docs/SUPPORT_MATRIX.md) for current firmware status.

---

## Beyond the PC: full device and operating-system ecosystem

[`integrations/`](integrations/) is the cross-device layer that makes the project larger than a conventional embedded driver repository.

### Phones and tablets

- Android
- iOS / iPadOS
- HarmonyOS / OpenHarmony
- browser/PWA clients where practical

### Desktop and open operating systems

- Windows
- macOS
- Linux
- ChromeOS/Linux workflows
- Linux SBCs
- OpenWrt gateways
- Zephyr/open edge systems

### Smart watches and wearables

- watchOS
- Wear OS
- HarmonyOS/OpenHarmony wearable ecosystems
- Garmin-class devices
- Zepp OS-class devices

### Smart earbuds / headphones / ear-EEG

- wearable acquisition architectures
- BLE companion streaming
- auditory ERP/BCI synchronization
- audio neurofeedback endpoints

### Smart glasses / AR / XR

- Android-based smart glasses
- Android XR-class devices
- visionOS-class devices
- EEG + eye-tracking research paths
- SSVEP/P300 stimulus and event-marker integration

### Smart-home and ambient computing

- Home Assistant
- openHAB
- Node-RED
- MQTT
- Matter-facing application bridges where appropriate

### Common transport layer

- USB CDC / serial
- BLE GATT
- TCP / UDP
- WebSocket
- MQTT
- Lab Streaming Layer (LSL)
- OSC

The architectural goal is **one ADS1299 data model, many reliable destinations**. Device-specific apps should share channel ordering, timestamps, sequence counters, metadata and integrity semantics instead of inventing incompatible formats.

See **[`integrations/README.md`](integrations/README.md)** for the full roadmap and validation rules.

---

## PC tools and common data protocol

<p align="center">
  <img src="assets/images/homepage/07-host-packets.svg" alt="Fields in the draft SDK host packet" width="100%">
</p>

All controllers should present the same logical data format to upper software layers whenever practical.

PC-side tools live in [`pc_tools/`](pc_tools/), while the firmware packet encoder is shared from [`firmware/common/data_packet/`](firmware/common/data_packet/).

The common packet includes sequence and integrity information so dropped frames and corrupted packets can be detected rather than silently ignored.

---

## EEG analysis: Python, MATLAB and R

<p align="center">
  <img src="assets/images/homepage/08-eeg-workflow.svg" alt="EEG workflow from inspection to preprocessing and features" width="100%">
</p>

[`eeg_analysis/`](eeg_analysis/) is intended to become a readable learning and research toolkit rather than a collection of disconnected scripts.

Coverage includes or is planned for:

- rereferencing;
- notch and band-pass filtering;
- FFT / PSD;
- delta, theta, alpha, beta and gamma band power;
- alpha peak analysis;
- time-domain features;
- Hjorth parameters;
- ERP extraction and baseline correction;
- artifact and quality-control workflows;
- connectivity analysis;
- feature extraction;
- classical machine learning;
- interoperability with established ecosystems such as MNE-Python, EEGLAB and FieldTrip where appropriate.

The goal is to let a beginner understand the method while still providing a path toward reproducible research workflows.

---

## BCI: from ADS1299 acquisition to brain-computer interface

<p align="center">
  <img src="assets/images/homepage/09-bci-examples.svg" alt="SSVEP, motor imagery and P300 research examples" width="100%">
</p>

BCI is a **first-class core layer** of this project, not an afterthought.

[`bci/`](bci/) is organized around the paradigms a learner or researcher actually wants to build.

### SSVEP

- FFT / harmonic inspection
- CCA
- FBCCA
- online sliding-window recognition

### Motor imagery

- ERD / ERS
- CSP
- FBCSP
- LDA / SVM
- Riemannian approaches
- online classification

### P300

- ERP extraction
- amplitude and latency
- xDAWN roadmap
- classification pipelines
- online P300 workflow

### Common BCI methods

- classical classifiers;
- Riemannian geometry;
- evaluation and cross-validation;
- online ring buffers and windowing;
- future deep-learning baselines where they add real value.

The long-term objective is unusual for an ADS1299 repository: a reproducible path from **electrodes and AFE registers** all the way to **BCI algorithms and real device interfaces** in the same ecosystem.

---

## Quality policy

<p align="center">
  <img src="assets/images/homepage/10-validation.svg" alt="Reference, build evidence and bench evidence" width="100%">
</p>

This repository values **correctness, reproducibility and clear documentation more than folder count**.

A platform is not called complete because a few source files exist.

A mature acquisition project should ultimately prove:

1. clean build from documented tools;
2. correct SPI Mode 1 operation;
3. ADS1299 hardware reset;
4. device-ID read;
5. register read/write;
6. internal test signal on all eight channels;
7. correct 27-byte frame acquisition;
8. correct signed 24-bit conversion;
9. packet sequence / integrity checking;
10. documented wiring and expected output;
11. real-hardware validation before `Bench-tested` status;
12. long-run acquisition before `24h-tested` status.

A mature device/OS integration should also document the exact target, transport, reconnect behavior, tested throughput, latency assumptions, packet-loss handling and real-device evidence.

If you find a mistake, unclear explanation, unsupported assumption or platform issue, please open an Issue or Pull Request. Engineering corrections are welcome.

---

## Project direction

Our engineering target is to make ADS1299-Core-SDK a useful, well-documented and verifiable open development resource for ADS1299-based EEG and BCI projects.

The target is not defined by repository size alone. It is defined by whether one public project can connect the complete chain:

**ADS1299 silicon → hardware → MCU → FPGA → 8/16/32/64CH → PC → Android/Apple/Linux → watches/earbuds/glasses/XR → smart-home/edge systems → Python/MATLAB/R → EEG → BCI → education → research → product prototyping.**

That combination is the project's identity.

Progress is measured through working code, documented interfaces, validation evidence, reproducible workflows and community contributions—not unsupported rankings.

---

## Contributing

Firmware engineers, mobile developers, FPGA developers, biomedical engineers, neuroscientists, signal-processing researchers, BCI developers, wearable/XR developers, educators, students and hardware teams are welcome.

Please read [`CONTRIBUTING.md`](CONTRIBUTING.md) before submitting a new platform or major algorithm contribution.

---

## Collaboration & professional support

The project is maintained from a **biomedical engineering / medical research** perspective with interests spanning physiological-signal hardware, EEG/BCI, embedded systems and translational research.

Academic and engineering collaboration is welcome, including areas such as:

- ADS1299 hardware and firmware development;
- EEG / BCI system development;
- Android / Apple / Linux / wearable / XR integration;
- smart-earbud, smart-glasses and multimodal wearable research;
- multi-channel physiological acquisition systems;
- medical-device R&D and prototype development;
- research collaboration and technical discussion;
- EEG/BCI experiment and analysis consultation;
- academic paper and research-method collaboration;
- university teaching, technical courses, workshops and laboratory training;
- company / laboratory integration and custom engineering discussions.

---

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

For public technical questions that may help other developers, GitHub Issues are preferred. For direct collaboration or professional inquiries, email is welcome:

- **Gmail:** yuguoyu520@gmail.com
- **Email:** yuguoyu123456@126.com

---

## Intended use

This repository is intended for **research, education, prototyping and engineering development**. It is not, by itself, a certified medical device, diagnostic system or clinically validated software stack.

---

## Biomedical Engineering & BCI Student Support Initiative

Beyond the technical platform, **ADS1299-Core-SDK** also supports a planned international student-support initiative for **biomedical engineering, brain-computer interfaces (BCI), open hardware, open science, scientific education and early-stage research participation**.

The initiative is intended to help students gain practical access to EEG/BCI research and engineering through open educational resources, reference designs, development tools and, when resources permit, hardware support, PCB/component support or small research grants.

Key goals include:

- reducing barriers to biomedical engineering and BCI research;
- supporting student-led EEG, biosignal, embedded-system, open-hardware and signal-processing projects;
- encouraging reproducible engineering, open science and responsible research practices;
- expanding access for students and early-career researchers in resource-limited environments;
- connecting education, open-source engineering and real research participation.

The long-term vision may include establishing a formally registered nonprofit or foundation when appropriate. Until such an entity is legally established, this activity is described as an **independent student-support initiative** rather than a registered charitable foundation.

No active funding round or grant program is implied by this README. Future calls, if launched, will publish their own eligibility criteria, budget, review process and award conditions.

See **[`bme_bci_student_foundation/`](bme_bci_student_foundation/)** for the mission, governance, student-grant framework, application templates, transparency materials and SDG-alignment documentation.

For student-support, academic collaboration, sponsorship or related inquiries:

- **Gmail:** yuguoyu520@gmail.com
- **Email:** yuguoyu123456@126.com

---

## Project preview artwork

The standalone social-preview graphic is available for repository sharing and project announcements:

[View social-preview.svg](assets/images/social-preview.svg)

