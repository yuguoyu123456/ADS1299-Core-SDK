<p align="center">
  <img src="assets/images/cartoon/01-hero.jpg" alt="ADS1299-Core-SDK 总览" width="100%">
</p>

<h1 align="center">ADS1299-Core-SDK</h1>

<p align="center">
  围绕 TI ADS1299 模拟前端构建的开源脑电（EEG）采集、信号处理与脑机接口（BCI）开发套件。
</p>

<p align="center">
  <a href="https://github.com/yuguoyu123456/ADS1299-Core-SDK/actions/workflows/core-ci.yml"><img src="https://github.com/yuguoyu123456/ADS1299-Core-SDK/actions/workflows/core-ci.yml/badge.svg" alt="core-ci"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-MIT-blue.svg?style=flat-square" alt="MIT License"></a>
  <a href="firmware/mcu/"><img src="https://img.shields.io/badge/MCU_%2F_RISC--V-210_%E6%AC%BE-2563EB?style=flat-square" alt="210 MCU and RISC-V"></a>
  <a href="firmware/fpga/"><img src="https://img.shields.io/badge/FPGA-25_%E6%AC%BE_Verilog-0D9488?style=flat-square" alt="25 FPGA"></a>
  <a href="firmware/linux_compute/"><img src="https://img.shields.io/badge/Linux_%E7%AE%97%E5%8A%9B%E6%9D%BF-6_%E6%AC%BE_Rockchip-EA580C?style=flat-square" alt="6 Rockchip Linux"></a>
  <a href="eeg_analysis/"><img src="https://img.shields.io/badge/%E8%84%91%E7%94%B5%E4%B8%8EBCI-Python_%7C_MATLAB_%7C_R-7C3AED?style=flat-square" alt="Python MATLAB R"></a>
</p>

<p align="center">
  <a href="README.md">English</a> | <strong>简体中文</strong>
</p>

<p align="center">
  <a href="#快速运行">快速运行</a> ·
  <a href="getting_started/">新手入门</a> ·
  <a href="firmware/mcu/">210 款 MCU/RISC-V</a> ·
  <a href="firmware/fpga/">25 款 FPGA</a> ·
  <a href="firmware/transport/">6 种传输后端</a> ·
  <a href="eeg_analysis/">EEG 分析</a> ·
  <a href="bci/">BCI 算法</a> ·
  <a href="docs/SUPPORT_MATRIX.md">支持矩阵</a>
</p>

---

**ADS1299-Core-SDK** 将 ADS1299 脑电与脑机接口研发链路的各层整合在同一个仓库中：一套硬件无关的 C11 核心驱动、210 款国内外 MCU/RISC-V 板级适配与端到端 Demo、25 款国内外主流 FPGA 的 Verilog RTL 与串口打包工程、6 款 Rockchip Linux 算力板用户态驱动、统一 49 字节 CRC-16 数据包与 6 种传输后端、PC 端校验/回放/绘图工具，以及 Python / MATLAB / R 脑电分析与 SSVEP / 运动想象 / P300 算法包。

各平台当前的验证深度在 [`docs/SUPPORT_MATRIX.md`](docs/SUPPORT_MATRIX.md) 中如实分开标注：主机仿真与契约单测、目标工具链编译（`Compiles`）以及真实 ADS1299 实板测试（`Bench-tested`）互不混淆。

---

## 快速运行

即使手头暂时没有硬件，也可以直接克隆仓库，在电脑上生成合成脑电数据流并运行全部 241 个端到端 Demo（MCU 内置 ADS1299-8 SPI Mode 1 虚拟从机，FPGA 使用 Icarus Verilog 仿真）：

```bash
git clone https://github.com/yuguoyu123456/ADS1299-Core-SDK.git
cd ADS1299-Core-SDK

# 1. 生成 4 秒 8 通道 250 SPS 合成 Alpha 脑电数据（.bin 与 .csv），并进行 CRC-16 校验和微伏统计
python3 datasets/eeg/generate_synthetic_ads1299_dataset.py --paradigm alpha --seconds 4 --out-prefix /tmp/alpha
python3 pc_tools/python/packet_replay.py /tmp/alpha.bin --summary

# 2. 编译并运行全部 210 款 MCU Demo、25 款 FPGA Verilog 仿真和 6 款 Rockchip Linux CLI Demo
python3 tests/validate_all_full_demos.py
```

---

## 目录导航

| 模块 | 路径 | 说明 |
|---|---|---|
| 新手入门 | [`getting_started/`](getting_started/) | 从 SPI 读 ID 到首条脑电波形的顺序指引 |
| 硬件参考 | [`hardware/`](hardware/) | 单片核心板设计要点、16–64 通道多片 SPI 架构、电气隔离安全说明 |
| 核心 C 驱动 | [`firmware/core_driver/ads1299/`](firmware/core_driver/ads1299/) | 唯一公共 ADS1299-4/6/8 寄存器、指令、BIAS、导联脱落与解帧库 |
| MCU / RISC-V | [`firmware/mcu/`](firmware/mcu/) | 210 款芯片目录，均含 `ads1299_port/`、板级绑定与 `examples/*_full_demo.c` |
| FPGA RTL | [`firmware/fpga/`](firmware/fpga/) | 25 款 FPGA 包，含 SPI Mode 1 主机、解帧器、硬件 CRC-16 串口顶层与仿真 |
| Linux 算力板 | [`firmware/linux_compute/`](firmware/linux_compute/) | 6 款 Rockchip（`RK3288`–`RK3588`）`spidev`/`gpiochip` 驱动与 CLI Demo |
| 协议与传输层 | [`firmware/common/`](firmware/common/)、[`firmware/transport/`](firmware/transport/) | 49 字节 CRC-16 编码器 + UART / USB / BLE / Wi-Fi / Ethernet / LSL 后端 |
| PC 端工具 | [`pc_tools/`](pc_tools/) | `packet.py`、离线回放校验 `packet_replay.py`、串口采集与实时绘图 |
| 数据集与合成器 | [`datasets/`](datasets/) | 零依赖合成 EEG/BCI 数据脚本及公开科研数据集索引 |
| EEG 信号分析 | [`eeg_analysis/`](eeg_analysis/) | Python、MATLAB/Octave、R 三语言滤波、Welch PSD、频段能量、ERP、相干性 |
| BCI 范式算法 | [`bci/`](bci/) | SSVEP（CCA/FBCCA/TRCA）、运动想象（CSP/ERD/ERS）、P300 与在线环形缓冲 |
| 跨设备接入 | [`integrations/`](integrations/) | 手机端、桌面端、Web PWA、Linux 网关、可穿戴、XR 与智能家居接入文档 |
| 脑区与电极 | [`brain_regions/`](brain_regions/) | Brodmann 分区、10-20 / 10-10 电极体系与皮层映射参考 |
| 文档与测试 | [`docs/`](docs/)、[`tests/`](tests/)、[`tools/`](tools/) | 支持矩阵、多片 SPI 规范、C/Python/Verilog 自动化测试与生成器 |

---

## 硬件点亮顺序

<p align="center">
  <img src="assets/images/cartoon/02-bringup-adventure.jpg" alt="ADS1299 五步硬件点亮流程" width="100%">
</p>

每款 MCU 目录均按以下 5 步渐进排查接线、SPI 时序与模拟底噪问题：

| 步骤 | 对应文件 | 验证目标 |
|---:|---|---|
| 1 | `board/board_ads1299_config.h` | 检查供电轨，填入引脚配置，确认 SPI Mode 1（`CPOL=0, CPHA=1`）、MSB-first、软件 `CS` |
| 2 | `examples/probe_id.c` | 硬件复位 → `SDATAC` → 读取 `ID` 寄存器（`0x3E` / `0x3D` / `0x3C`） |
| 3 | `examples/internal_test.c` | 开启内部方波测试信号，验证全部活动通道数字链路 |
| 4 | `examples/input_short.c` | 输入短接底噪测试，排查电源纹波与数字串扰 |
| 5 | `examples/eeg_250sps.c`、`stream_bounded.c`、`*_full_demo.c` | 250 SPS 采集、定长环形队列解耦与 49 字节 CRC-16 帧输出 |

---

## 系统架构

<p align="center">
  <img src="assets/images/cartoon/03-fullstack-architecture.jpg" alt="ADS1299 全栈脑电与脑机接口系统架构" width="100%">
</p>

```mermaid
flowchart LR
    A["电极与脑电帽"] --> B["ADS1299 模拟前端\n(8-64 通道, 24-bit)"]
    B --> C["核心驱动与端口层\n210 MCU / 25 FPGA / 6 Linux"]
    C --> D["49 字节 CRC-16 数据包\nUART / USB / BLE / Wi-Fi / Eth / LSL"]
    D --> E["主机与多端接收\npc_tools / integrations"]
    E --> F["EEG 信号分析\nPython / MATLAB / R"]
    F --> G["BCI 范式\nSSVEP / 运动想象 / P300"]
```

所有 ADS1299 寄存器地址、通道配置、BIAS/SRB/导联脱落逻辑与 24 位补码换算仅存在于 [`firmware/core_driver/ads1299/`](firmware/core_driver/ads1299/)。MCU 端口层只负责 SPI、GPIO、DRDY 与微秒延时回调；FPGA RTL 只负责字节收发与帧解析，不夹杂寄存器业务策略。

---

## 硬件平台覆盖（210 款 MCU + 25 款 FPGA + 6 款 Linux 算力板）

<p align="center">
  <img src="assets/images/cartoon/04-hardware-targets-241.jpg" alt="一套核心驱动覆盖 210 款 MCU/RISC-V、25 款 FPGA 和 6 款 Linux 算力板" width="100%">
</p>

- **MCU 与 RISC-V（`firmware/mcu/`，210 款）：** 含 1–100 核心排名中的 85 款（[`catalog.json`](firmware/mcu/catalog.json)）、101–200 扩展清单 100 款（[`catalog_101_200.json`](firmware/mcu/catalog_101_200.json)）以及 25 款国产热门高出货量扩展型号（[`catalog_china_popular.json`](firmware/mcu/catalog_china_popular.json)）。涵盖 STM32/STM8、ESP32 全系、NXP i.MX RT/MCX/LPC、TI MSPM0/SimpleLink/TM4C/C2000、Nordic nRF、树莓派 RP2040/RP2350、Renesas RA/RX、Microchip SAM/PIC/AVR、Infineon、Silicon Labs，以及国内主流的 **兆易创新 GD32/GD32VF、沁恒 WCH CH32V/CH32X/CH58x/CH59x、先楫 HPMicro（HPM5300/6200/6750）、雅特力 AT32、极海 APM32、小华 HC32、灵动 MM32、国民技术 N32、新唐 NuMicro、普冉 PY32、武汉芯源 CW32、合宙 AirM2M、宏晶 STC32G/AI8051U、联盛德 W801、博流 BL602/BL616/BL702/BL808、算能 Milk-V、嘉楠 K210/K230**。
- **FPGA（`firmware/fpga/`，25 款）：** 含 15 款国际/排名包（71–85）及 10 款国产热门 FPGA 扩展（[`catalog_china_popular.json`](firmware/fpga/catalog_china_popular.json)），覆盖 AMD/Xilinx、Intel/Altera、Lattice、Microchip PolarFire、**紫光同创 Pango Micro（PGL22G/PGL50H/PG2L100H）、高云 Gowin（GW1N/GW1NSR/GW2A/GW5A）、安路 Anlogic（EG4/EF2/PH1A）、复旦微 Fudan Micro（FMQL/JFM7K）、京微齐力 CME（HME-M7）**、Tang 与 Efinix。全部 25 个目录均提供共享 SPI Mode 1 RTL、测试台以及通过 Icarus Verilog 仿真的顶层 49 字节硬件 CRC-16 串口流 Demo（`examples/ads1299_fpga_demo_top.v`）。
- **Linux 算力板（`firmware/linux_compute/Rockchip/`，6 款）：** 覆盖 `RK3288`、`RK3399`、`RK3566`、`RK3568`、`RK3576`、`RK3588`，提供 `spidev`/`gpiochip` 用户态驱动、板级配置契约单测及命令行采集/仿真工具 `ads1299_linux_demo.c`。

---

## 8 到 64 通道多片扩展

<p align="center">
  <img src="assets/images/cartoon/05-multi-channel-64ch.jpg" alt="共享 SPI 与独立 CS 的 8 到 64 通道扩展架构" width="100%">
</p>

针对 16 / 32 / 64 通道脑电系统，推荐采用**共享 `SCLK`/`MOSI`/`MISO` + 每片独立 `CS`** 的星型片选架构，配合同源 2.048 MHz `CLK` 扇出与统一 `START` 信号实现多片同步采样，兼顾独立寄存器回读与单点故障隔离。详见 [`hardware/multi_ads1299/`](hardware/multi_ads1299/) 与 [`docs/MULTI_ADS1299_SPI_ARCHITECTURE.md`](docs/MULTI_ADS1299_SPI_ARCHITECTURE.md)。

---

## 统一 49 字节数据包与 6 种传输后端

<p align="center">
  <img src="assets/images/cartoon/07-packet-transport.jpg" alt="统一 49 字节 CRC-16 数据帧与 6 种传输后端" width="100%">
</p>

| 字节偏移 | 长度 | 字段 | 说明 |
|---:|---:|---|---|
| `0..1` | 2 B | `SYNC` | 同步头 `0xA5`、`0x5A` |
| `2` | 1 B | `VERSION` | 协议版本（`0x00`） |
| `3` | 1 B | `FLAGS` | 状态与溢出标记位 |
| `4..7` | 4 B | `SEQUENCE` | 小端 `uint32` 递增帧序号 |
| `8..11` | 4 B | `TIMESTAMP_US` | 小端 `uint32` 微秒时间戳 |
| `12..14` | 3 B | `STATUS` | 原始 24 位 ADS1299 状态字（`0xC0` 头 + 导联脱落/GPIO） |
| `15..46` | 32 B | `CHANNELS` | 8 路小端 `int32` 符号扩展后的 24 位采样值 |
| `47..48` | 2 B | `CRC16` | 针对 `2..46` 字节的小端 CRC-16/CCITT-FALSE 校验 |

- 固件端打包库：[`firmware/common/data_packet/`](firmware/common/data_packet/)
- 传输层后端：[`firmware/transport/`](firmware/transport/)（`uart/`、`usb/`、`ble/`、`wifi/`、`ethernet/` 与 `lsl/ads1299_lsl_bridge.py`）
- 电脑端工具：[`pc_tools/python/`](pc_tools/python/)（`packet.py`、`packet_replay.py`、`serial_reader.py`、`record_csv.py`、`live_plot.py`）

---

## EEG 信号分析与 BCI 算法

<p align="center">
  <img src="assets/images/cartoon/06-eeg-bci-lab.jpg" alt="Python、MATLAB、R 脑电分析与 SSVEP、P300、运动想象 BCI" width="100%">
</p>

- **EEG 分析（[`eeg_analysis/`](eeg_analysis/)）：** 提供 Python（`ads1299_eeg`）、MATLAB/Octave（`+ads1299eeg`）与 R（`ads1299eeg`）三套带单元测试的分析包，包含 24 位换算、CAR 重参考、陷波与带通滤波、Welch 功率谱、各频段能量、Alpha 峰值、Hjorth 参数、分段、ERP 叠加、相干性与质量报告。
- **BCI 范式（[`bci/`](bci/)）：** 涵盖 SSVEP（CCA、FBCCA、TRCA 与在线滑窗识别）、运动想象（CSP、ERD/ERS、LDA、黎曼对数欧氏基线）、P300 ERP 与在线环形缓冲。
- **数据集（[`datasets/`](datasets/)）：** 内置合成脑电脚本 `generate_synthetic_ads1299_dataset.py`（支持 `alpha`、`ssvep`、`p300`、`mi`、`test_signal`），并整理了 PhysioNet、清华 SSVEP/BETA、BCI Competition IV 等公开数据集入口。

---

## 跨设备生态与自动化验证

<p align="center">
  <img src="assets/images/cartoon/08-cross-device-ci.jpg" alt="跨设备生态与 CI 自动化验证" width="100%">
</p>

- **跨设备接入（[`integrations/`](integrations/)）：** 包含手机端（Android / iOS / HarmonyOS / Web PWA）、桌面系统、Linux 边缘网关（`open_edge_systems/linux_gateway/`）、智能手表、耳道 EEG、XR 眼镜与智能家居（MQTT / Home Assistant / Node-RED）接入方案。
- **自动化 CI 校验：**
  - `tests/validate_all_full_demos.py`：编译运行全部 210 款 MCU 端到端 Demo、仿真 25 款 FPGA 顶层串口打包 Demo、运行 6 款 Rockchip Linux CLI Demo。
  - `tests/validate_mcu_bindings.py`：在 `-std=c11 -Wall -Wextra -Werror` 下编译运行 159 个 MCU 的 477 项板级单测与 795 个渐进示例。
  - 独立交叉编译 CI：覆盖 STM32F4/H7、ESP32/C2/C3/C5/H2/P4、RP2040/RP2350、nRF52/nRF53、GD32F450、CH32V307、Rockchip Linux、MATLAB/Octave、R 与 Python。

---

## 团队与合作交流

欢迎嵌入式、FPGA、生物医学工程与 BCI 方向的开发者参与贡献，提交规范见 [`CONTRIBUTING.md`](CONTRIBUTING.md)。

### 博士生导师
- **余冬川 教授（Prof. Dongchuan Yu）** — 大学教授、博士生导师，跨学科研究涵盖生物医学工程、医学、医疗器械、化学、生理学与病理学。

### 作者
- **于国雨（Guoyu Yu）** — 郑州大学医学前沿交叉研究院（原郑州大学医学科学院）生物医学工程/医学博士研究生。
- **研究与工程方向：** 临床小样本表格机器学习（LightGBM、XGBoost、CatBoost、TabPFN），模拟前端（AFE）电路设计、芯片级嵌入式开发、软件系统、三维结构设计及临床医学/病理学。

公共技术问题建议直接提交 GitHub Issue；科研合作、教学与工程交流欢迎邮件联系：
- **Gmail:** yuguoyu520@gmail.com
- **Email:** yuguoyu123456@126.com

---

## 生物医学工程与 BCI 学生支持计划

项目配套规划了面向高校学生与青年研究者的开放教育与硬件支持倡议，章程与申请模板见 [`bme_bci_student_foundation/`](bme_bci_student_foundation/)。

## 使用声明与开源协议

本仓库基于 [MIT License](LICENSE) 开源，仅用于**科研、教学、原型开发与工程验证**，不构成经认证的医疗器械或临床诊断系统。
