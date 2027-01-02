<p align="center">
  <img src="assets/images/cartoon/01-hero.jpg" alt="ADS1299-Core-SDK 总览" width="100%">
</p>

<h1 align="center">ADS1299-Core-SDK</h1>

<p align="center">
  围绕 TI ADS1299 24 位高精度模拟前端构建的开源脑电（EEG）采集、嵌入式信号处理与多范式脑机接口（BCI）全栈工程套件。
</p>

<p align="center">
  <a href="https://github.com/yuguoyu123456/ADS1299-Core-SDK/actions/workflows/core-ci.yml"><img src="https://github.com/yuguoyu123456/ADS1299-Core-SDK/actions/workflows/core-ci.yml/badge.svg" alt="core-ci"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-MIT-blue.svg?style=flat-square" alt="MIT License"></a>
  <a href="firmware/mcu/"><img src="https://img.shields.io/badge/MCU_%2F_RISC--V-210_%E6%AC%BE-2563EB?style=flat-square" alt="210 MCU and RISC-V"></a>
  <a href="firmware/fpga/"><img src="https://img.shields.io/badge/FPGA-25_%E6%AC%BE_Verilog-0D9488?style=flat-square" alt="25 FPGA"></a>
  <a href="firmware/linux_compute/"><img src="https://img.shields.io/badge/Linux_%E7%AE%97%E5%8A%9B%E6%9D%BF-8_%E5%A4%A7%E5%B9%B3%E5%8F%B0-EA580C?style=flat-square" alt="8 Linux SBCs"></a>
  <a href="eeg_analysis/"><img src="https://img.shields.io/badge/%E8%84%91%E7%94%B5%E4%B8%8EBCI-C11_%7C_Python_%7C_MATLAB_%7C_R-7C3AED?style=flat-square" alt="C11 Python MATLAB R"></a>
</p>

<p align="center">
  <a href="README.md">English</a> | <strong>简体中文</strong>
</p>

<p align="center">
  <a href="#快速运行">快速运行</a> ·
  <a href="getting_started/">新手与交互实验</a> ·
  <a href="docs/PRODUCT_SELECTION_GUIDE.md">选型指南</a> ·
  <a href="firmware/mcu/">210 款 MCU/RISC-V</a> ·
  <a href="firmware/fpga/">25 款 FPGA</a> ·
  <a href="firmware/linux_compute/">8 款 Linux 算力板</a> ·
  <a href="eeg_analysis/">EEG 分析</a> ·
  <a href="bci/">BCI 算法</a> ·
  <a href="integrations/mobile/web_pwa/">Web PWA 示波器</a> ·
  <a href="docs/SUPPORT_MATRIX.md">支持矩阵</a>
</p>

---

**ADS1299-Core-SDK** 将 TI ADS1299 脑电与脑机接口从芯片级硬件点亮、产线测试、嵌入式 DSP 到科研分析与跨端可视化的完整链路整合在同一套 MIT 开源仓库中：

- **数据手册级 C11 核心驱动与片上 DSP**：零堆内存 ADS1299-4/6/8 核心驱动（严格遵循 TI SBAS499C `tSCCS` / `tSDECODE` 时序保护、8–64 通道独立 CS 并行多片同步、交直流导联脱落阻抗估算），配套片上 C11 无锁环形缓冲、50/60 Hz 陷波/带通二阶滤波器组、Goertzel SSVEP 检测与多分类线性 LDA（[`firmware/core_driver/ads1299/`](firmware/core_driver/ads1299/)、[`firmware/common/dsp/`](firmware/common/dsp/)）。
- **243 套硬件工程全覆盖**：**210 款国内外 MCU / RISC-V**、**25 款国内外主流 FPGA**（非阻塞流式 49 字节硬件 CRC-16 串口顶层）以及 **8 款主流 Linux 算力板**（**Rockchip `RK3288`–`RK3588`、树莓派 4/5、NVIDIA Jetson Orin**，支持 Linux GPIO v2/v1 字符设备）。
- **硬件规格计算器与一线工位防呆 FCT 规范**：提供机器可读引脚/电源轨规范、低噪声 C0G/0.1% BOM、1–8 片 SPI 带宽与底噪计算器、一线万用表上电防呆 SOP（故障码 `E01..E12`）与自动化 `.bin` 产测判级脚本（[`hardware/`](hardware/)、[`pcb_products/`](pcb_products/)）。
- **脑区图谱、EDF/BIDS 科研导出与现代 Web PWA 示波器**：内置 BA1–BA52 分区与 68 点 10-10 电极坐标及 SVG 脑地形图生成工具（[`brain_regions/`](brain_regions/)）、16-bit 标准 EDF 与 BIDS-EEG 导出器、Python/MATLAB/R 脑电分析包、SSVEP / 运动想象（FBCSP）/ P300（xDAWN）算法库，以及支持免硬件内置仿真、拖拽 `.bin` 回放、实时 FFT 频谱和 10-20 导联脱落监测的 **Web PWA 脑电示波器**（[`integrations/mobile/web_pwa/`](integrations/mobile/web_pwa/)）。

各平台当前的验证深度在 [`docs/SUPPORT_MATRIX.md`](docs/SUPPORT_MATRIX.md) 中如实分开标注：主机仿真与契约单测、目标工具链编译（`Compiles`，14 款 MCU）以及真实 ADS1299 实板测试（`Bench-tested`）互不混淆。

---

## 快速运行

无需连接物理硬件，克隆仓库即可一键完成环境体检、5 节虚拟 ADS1299 交互实验、生成合成脑电并导出标准 EDF/BIDS 文件，以及运行全部 **243** 个端到端 MCU、FPGA 与 Linux 算力板 Demo：

```bash
git clone https://github.com/yuguoyu123456/ADS1299-Core-SDK.git
cd ADS1299-Core-SDK

# 1. 一键环境与全仓健康体检
python3 tools/sdk_doctor.py --quick

# 2. 免硬件 5 节交互式 ADS1299 学生实验课
python3 getting_started/interactive_lab.py --non-interactive

# 3. 生成 4 秒 8 通道 250 SPS 合成脑电，校验 CRC-16 并导出标准 16-bit EDF 与 BIDS 元数据
python3 datasets/eeg/generate_synthetic_ads1299_dataset.py --paradigm alpha --seconds 4 --bids --out-prefix /tmp/alpha
python3 pc_tools/python/packet_replay.py /tmp/alpha.bin --edf /tmp/alpha.edf --summary

# 4. 编译并运行全部 210 款 MCU Demo、25 款 FPGA Verilog 仿真和 8 款 Linux 算力板 CLI Demo
python3 tests/validate_all_full_demos.py
```

---

## 目录导航

| 模块 | 路径 | 说明 |
|---|---|---|
| 新手与虚拟实验 | [`getting_started/`](getting_started/) | 5 步硬件点亮流程、5 节免硬件交互实验 [`interactive_lab.py`](getting_started/interactive_lab.py) 与排障决策树 [`TROUBLESHOOTING_DECISION_TREE.md`](getting_started/TROUBLESHOOTING_DECISION_TREE.md) |
| 硬件与参数计算 | [`hardware/`](hardware/) | 核心板引脚/供电 JSON、低噪声 C0G/LDO BOM 表、8–64 通道 [`spi_timing_and_noise_calculator.py`](hardware/multi_ads1299/spi_timing_and_noise_calculator.py)、隔离安全设计 |
| 产线与台架 FCT | [`pcb_products/`](pcb_products/) | 一线工位防呆上电与万用表检测 SOP（[`FACTORY_BENCH_FCT_SOP.md`](pcb_products/FACTORY_BENCH_FCT_SOP.md)）、故障码 `E01..E12`、自动判级 [`fct_bench_runner.py`](pc_tools/python/fct_bench_runner.py) |
| 核心 C11 驱动 | [`firmware/core_driver/ads1299/`](firmware/core_driver/ads1299/) | 唯一公共 ADS1299-4/6/8 寄存器、时序保护、独立 CS 多片同步、BIAS、导联脱落阻抗与解帧库 |
| 嵌入式 C11 DSP | [`firmware/common/dsp/`](firmware/common/dsp/) | 无锁 SPSC 环形缓冲、DF2T 50/60 Hz 陷波与带通滤波器组、交流导联脱落解调、Goertzel SSVEP、线性 LDA |
| MCU / RISC-V（210） | [`firmware/mcu/`](firmware/mcu/) | 210 款芯片目录，含 `ads1299_port/`、板级绑定、渐进示例与 `examples/*_full_demo.c` |
| FPGA RTL（25） | [`firmware/fpga/`](firmware/fpga/) | 25 款 FPGA 包，含 SPI Mode 1 主机、帧头校验解帧器、流式硬件 CRC-16 串口顶层与 Verilog 仿真 |
| Linux 算力板（8） | [`firmware/linux_compute/`](firmware/linux_compute/) | 6 款 Rockchip（`RK3288`–`RK3588`）、树莓派 4/5（`BCM2711_BCM2712`）与 NVIDIA Jetson（`Orin_Nano_NX`）`spidev`/`gpiochip` 驱动 |
| 协议与 6 种传输 | [`firmware/common/data_packet/`](firmware/common/data_packet/)、[`firmware/transport/`](firmware/transport/) | 49 字节 CRC-16 编解码与字节流重同步器；UART（`>= 230400` 波特率）、USB、BLE、Wi-Fi、Ethernet 与 LSL 桥接 |
| PC 与临床格式工具 | [`pc_tools/`](pc_tools/) | `packet.py`、`packet_replay.py`（支持 CSV / 16-bit EDF / BIDS 导出）、`fct_bench_runner.py`、`record_csv.py`、`live_plot.py` |
| 数据集与合成器 | [`datasets/`](datasets/) | 支持眨眼/肌电/导联脱落伪迹与 BIDS 侧车文件的合成脑电生成器及公开科研数据集索引 |
| EEG 信号分析 | [`eeg_analysis/`](eeg_analysis/) | Python（`ads1299_eeg`）、MATLAB/Octave（`+ads1299eeg`）、R（`ads1299eeg`）：PSD、IAF、SEF95、ERP、iCoh、wPLI、熵特征 |
| 多范式 BCI 算法 | [`bci/`](bci/) | SSVEP（`CCA`、`FBCCA`、`TRCA`、`eTRCA`）、运动想象（CAR 安全 `CSP`、`FBCSP`、黎曼几何）、P300（`xDAWN`）、Shrinkage LDA -> C11 权重导出 |
| Web PWA 与跨端 | [`integrations/`](integrations/) | 仪器级 [`web_pwa/`](integrations/mobile/web_pwa/)（实时 FFT、10-20 导联图、拖拽 `.bin` 回放）、WebSocket 网关及 MQTT/BLE/XR/耳道脑电桥接脚本 |
| 脑区与导联图谱 | [`brain_regions/`](brain_regions/) | BA1–BA52 JSON、68 导联 10-10 坐标、8–64 通道 ADS1299 导联预设（`.json` + C11 `.h`）及 [`brain_atlas.py`](brain_regions/brain_atlas.py) SVG 脑地形图 |
| 选型、文档与测试 | [`docs/`](docs/)、[`tests/`](tests/)、[`tools/`](tools/) | [`PRODUCT_SELECTION_GUIDE.md`](docs/PRODUCT_SELECTION_GUIDE.md)、[`SUPPORT_MATRIX.md`](docs/SUPPORT_MATRIX.md)、[`sdk_doctor.py`](tools/sdk_doctor.py) 及全套 C/Python/Verilog 测试 |

---

## 硬件点亮顺序

<p align="center">
  <img src="assets/images/cartoon/02-bringup-adventure.jpg" alt="ADS1299 五步硬件点亮流程" width="100%">
</p>

每款硬件平台均按以下 5 步渐进排查供电轨、SPI Mode 1 时序与模拟底噪问题，严禁跳过短接底噪直接接人体电极：

| 步骤 | 对应文件 / SOP | 验证目标 |
|---:|---|---|
| 1 | `board/board_ads1299_config.h` + [`FACTORY_BENCH_FCT_SOP.md`](pcb_products/FACTORY_BENCH_FCT_SOP.md) | SPI 通电前万用表 5 点核验（`VCAP1 ≈ AVSS + 1.2 V`、`VREFP ≈ 4.5 V`），确认 SPI Mode 1（`CPOL=0, CPHA=1`）、软件 `CS` |
| 2 | `examples/probe_id.c` | 硬件复位 → `SDATAC` → 读取 `ID` 寄存器（`0x3E` / `0x3D` / `0x3C`） |
| 3 | `examples/internal_test.c` | 开启 TI SBAS499C 内部 `±1875 µV`（`1×`）校准方波，验证全部 8 通道数字链路 |
| 4 | `examples/input_short.c` | 输入内部短接（`CHnSET = 0x01`）底噪测试（250 SPS / Gain 24 下 `< 1.0 µVrms`） |
| 5 | `examples/eeg_250sps.c`、`stream_bounded.c`、`*_full_demo.c` | 250 SPS 连续采集、环形队列解耦与 49 字节 CRC-16 数据帧输出 |

---

## 系统架构

<p align="center">
  <img src="assets/images/cartoon/03-fullstack-architecture.jpg" alt="ADS1299 全栈脑电与脑机接口系统架构" width="100%">
</p>

```mermaid
flowchart LR
    A["10-20 脑电帽与干/湿电极"] --> B["ADS1299 模拟前端\n(8-64 通道, 24-bit)"]
    B --> C["核心驱动与 C11 DSP\n210 MCU / 25 FPGA / 8 Linux"]
    C --> D["49 字节 CRC-16 数据包\nUART / USB / BLE / Wi-Fi / Eth / LSL"]
    D --> E["主机、EDF/BIDS 与 Web PWA\npc_tools / integrations"]
    E --> F["EEG 信号分析\nPython / MATLAB / R"]
    F --> G["多范式 BCI\nSSVEP / 运动想象 / P300"]
```

所有 ADS1299 寄存器地址、通道配置、BIAS/SRB/导联脱落逻辑与 24 位补码换算严格收敛于 [`firmware/core_driver/ads1299/`](firmware/core_driver/ads1299/)。MCU 与 Linux 端口层只负责 SPI、GPIO、DRDY 与微秒延时回调；FPGA RTL 只负责字节收发与帧头/CRC 校验。

---

## 硬件平台覆盖（210 款 MCU + 25 款 FPGA + 8 款 Linux 算力板）

<p align="center">
  <img src="assets/images/cartoon/04-hardware-targets-241.jpg" alt="一套核心驱动覆盖 210 款 MCU/RISC-V、25 款 FPGA 和 8 款 Linux 算力板" width="100%">
</p>

- **MCU 与 RISC-V（[`firmware/mcu/`](firmware/mcu/)，210 款）：** 涵盖 STM32/STM8、ESP32 全系、NXP i.MX RT/MCX/LPC、TI MSPM0/SimpleLink/TM4C/C2000、Nordic nRF52/53/54/91、树莓派 RP2040/RP2350、Renesas RA/RX、Microchip SAM/PIC/AVR、Infineon、Silicon Labs，以及国内主流 **兆易创新 GD32/GD32VF、沁恒 WCH CH32V/CH58x/CH59x、先楫 HPMicro（HPM5300/6200/6750）、雅特力 AT32、极海 APM32、小华 HC32、灵动 MM32、国民技术 N32、新唐 NuMicro、普冉 PY32、武汉芯源 CW32、合宙 AirM2M、宏晶 STC32G/AI8051U、联盛德 W801、博流 BL602/616/702/808、算能 Milk-V、嘉楠 K210/K230**。
- **FPGA（[`firmware/fpga/`](firmware/fpga/)，25 款）：** 覆盖 AMD/Xilinx、Intel/Altera、Lattice、Microchip PolarFire、**紫光同创 Pango Micro（PGL22G/PGL50H/PG2L100H）、高云 Gowin（GW1N/GW1NSR/GW2A/GW5A）、安路 Anlogic（EG4/EF2/PH1A）、复旦微 Fudan Micro（FMQL/JFM7K）、京微齐力 CME（HME-M7）**、Tang 与 Efinix，全部通过 Icarus Verilog 仿真。
- **Linux 算力板（[`firmware/linux_compute/`](firmware/linux_compute/)，8 款）：** 覆盖 Rockchip（`RK3288`、`RK3399`、`RK3566`、`RK3568`、`RK3576`、`RK3588`）、**树莓派 4/5（`BCM2711_BCM2712`）** 与 **NVIDIA Jetson（`Orin_Nano_NX`）**，均支持 Linux GPIO v2 + v1 字符设备驱动与命令行采集/仿真工具。

---

## 8 到 64 通道多片扩展

<p align="center">
  <img src="assets/images/cartoon/05-multi-channel-64ch.jpg" alt="共享 SPI 与独立 CS 的 8 到 64 通道扩展架构" width="100%">
</p>

针对 16 / 32 / 64 通道脑电放大器，推荐采用**共享 `SCLK`/`MOSI`/`MISO` + 每片独立 `CS`**（`ads1299_group_read_frames_continuous`）的星型片选架构，配合同源 2.048 MHz `CLK` 扇出与统一 `START` 信号实现多片同步采样。选型与带宽核算见 [`docs/PRODUCT_SELECTION_GUIDE.md`](docs/PRODUCT_SELECTION_GUIDE.md) 与 [`docs/MULTI_ADS1299_SPI_ARCHITECTURE.md`](docs/MULTI_ADS1299_SPI_ARCHITECTURE.md)。

---

## 统一 49 字节数据包与 6 种传输后端

<p align="center">
  <img src="assets/images/cartoon/07-packet-transport.jpg" alt="统一 49 字节 CRC-16 数据帧与 6 种传输后端" width="100%">
</p>

| 字节偏移 | 长度 | 字段 | 说明 |
|---:|---:|---|---|
| `0..1` | 2 B | `SYNC` | 同步头 `0xA5`、`0x5A` |
| `2` | 1 B | `VERSION` | 协议版本（`0x00`） |
| `3` | 1 B | `FLAGS` | `[2:0]` 芯片序号、`[5:3]` 总芯片数-1、`[6]` 队列溢出、`[7]` 告警/导联脱落 |
| `4..7` | 4 B | `SEQUENCE` | 小端 `uint32` 递增帧序号 |
| `8..11` | 4 B | `TIMESTAMP_US` | 小端 `uint32` 微秒时间戳 |
| `12..14` | 3 B | `STATUS` | 原始 24 位 ADS1299 状态字（`0xC0` 头 + `LOFF_STATP` + `LOFF_STATN` + `GPIO[4:1]`） |
| `15..46` | 32 B | `CHANNELS` | 8 路小端 `int32` 符号扩展后的 24 位采样值 |
| `47..48` | 2 B | `CRC16` | 针对 `2..46` 字节的小端 CRC-16/IBM-3740（`0x1021`, 初值 `0xFFFF`）校验 |

---

## EEG 信号分析、多范式 BCI 与 Web PWA 示波器

<p align="center">
  <img src="assets/images/cartoon/06-eeg-bci-lab.jpg" alt="Python、MATLAB、R 脑电分析与 SSVEP、P300、运动想象 BCI" width="100%">
</p>

- **EEG 分析（[`eeg_analysis/`](eeg_analysis/)）：** Python（`ads1299_eeg`）、MATLAB/Octave（`+ads1299eeg`）与 R（`ads1299eeg`）三套带单元测试的分析包，涵盖 `.bin`/`.csv` 直读、CAR/双极重参考、陷波与带通滤波、Welch PSD、频段能量、个体 Alpha 峰值 `IAF`、频谱边缘频率 `SEF95`、排列熵与样本熵、ERP 叠加、相干性、PLV、抗容积传导 `iCoh`/`wPLI` 及质量评估。
- **BCI 范式（[`bci/`](bci/)）：** SSVEP（`CCA`、`FBCCA`、`TRCA`、`EnsembleTRCA` 与在线滑窗识别）、运动想象（CAR 安全的正则化 `CSP`、`FilterBankCSP`、`ERD/ERS`、黎曼对数欧氏基线）、P300（`xDAWN` 空域滤波）、支持直接导出 C11 嵌入式权重的多分类 `RegularizedLDA`，以及 Wolpaw ITR 与 Cohen's $\kappa$ 评估指标。
- **现代 Web PWA 与跨端桥接（[`integrations/`](integrations/)）：** 免构建 [`web_pwa/`](integrations/mobile/web_pwa/) 脑电示波器（内置 250 SPS 零硬件仿真器、拖拽 `.bin` 离线 CRC-16 回放、256 点 Hann FFT 实时频谱与五频段柱状图、10-20 导联脱落分布图、Okabe-Ito 色觉无障碍配色），配套 Linux WebSocket 边缘网关以及智能家居 MQTT、智能手表 BLE 20B 摘要、XR 刷新率审计、耳道脑电 GPIO 触发抖动分析脚本。

<p align="center">
  <img src="assets/images/cartoon/08-cross-device-ci.jpg" alt="跨设备生态与 CI 自动化验证" width="100%">
</p>

| 验证等级标签 | 含义 |
|---|---|
| `Planned` | 目录结构、端口契约与主机仿真 Demo 已就绪，目标厂商 SDK 交叉编译待接入 |
| `Reference` | 厂商中立 Verilog RTL 或参考接入工程，已通过仿真或主机契约验证 |
| `Compiles` | 已通过指定版本厂商工具链干净交叉编译（含 GitHub Actions 构建记录） |
| `Bench-tested` | 已在真实 ADS1299 硬件板卡上验证 ID 读取、内部校准方波、输入短接底噪与连续帧 |
| `24h-tested` | 已完成连续 24 小时实板采集压力测试并记录丢包率与 CRC 统计 |

---

## 团队与合作交流

欢迎嵌入式、FPGA、模拟前端、神经科学与 BCI 方向的开发者参与贡献，提交规范见 [`CONTRIBUTING.md`](CONTRIBUTING.md)。

### 博士生导师
- **余冬川 教授（Prof. Dongchuan Yu）** — 大学教授、博士生导师，跨学科研究涵盖生物医学工程、医学、医疗器械、化学、生理学与病理学。

### 作者
- **于国雨（Guoyu Yu）** — 郑州大学医学前沿交叉研究院（原郑州大学医学科学院）生物医学工程/医学博士研究生。
- **研究与工程方向：** 临床小样本表格机器学习（LightGBM、XGBoost、CatBoost、TabPFN），模拟前端（AFE）电路设计、芯片级嵌入式开发、软件系统、三维结构设计及临床医学/病理学。

公共技术问题建议直接提交 GitHub Issue；科研合作、教学与工程交流欢迎邮件联系：
- **Gmail:** yuguoyu520@gmail.com
- **Email:** yuguoyu123456@126.com

---

## 使用声明与开源协议

本仓库基于 [MIT License](LICENSE) 100% 免费开源，仅用于**科研、教学、原型开发与工程验证**，不构成经认证的医疗器械或临床诊断系统。
