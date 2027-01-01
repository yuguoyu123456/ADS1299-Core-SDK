# Kendryte_K230 ADS1299 Port

Global ecosystem rank: **225**. Status: **Planned**. Tier C. Hardware validation is not implied.

## Platform

- Vendor: Canaan / Kendryte
- Family / MCU: Kendryte_K230 / Kendryte_K230
- Architecture: T-Head C908 Dual-Core RISC-V + KPU
- Reference board: Select an official Kendryte_K230 evaluation board
- Official environment: CanMV / K230 SDK
- Compiler: vendor-supported compiler

## ADS1299 connection

Use SPI Mode 1 (CPOL=0, CPHA=1), MSB first. Keep CS software-controlled and
route DRDY, RESET, PWDN and START as independent GPIOs. Start at 4 MHz or less
until ID read, configuration readback and the internal test signal pass. The
reference pin assignment is documented in `board/pinmap.md`; confirm it against
the exact board revision before wiring.

## Repository layers

- ADS1299 behavior: `../../../core_driver/ads1299/`
- This platform's hardware-only adapter: `ads1299_port/`
- Minimal call flow: `examples/main_ads1299.c`
- Vendor-project procedure: `integration.md`

The port accepts SDK callbacks for SPI, GPIO and microsecond delay. It also
provides a millisecond helper without changing the stable Core port contract.
It never defines ADS1299 registers. UART, USB, BLE or Ethernet transport stays
in `firmware/transport/` and must not block a DRDY handler.

## 国产热门高出货量扩展型号（编号 225）

- 选型说明：新一代国产双核 C908 RISC-V 边缘 AI/BCI 处理器
- 内核架构：T-Head C908 Dual-Core RISC-V + KPU
- 官方 SDK：CanMV / K230 SDK
- 官方入口：[产品资料页](https://developer.canaan-creative.com/)

本目录已包含严格分层的 `ads1299_port/`、板级配置契约 `board/board_ads1299_config.h`、
失闭绑定层 `board/board_ads1299_binding.c`、官方 SDK 可选适配层、5 套渐进式联调示例、
完整 6 阶段端到端案例 Demo（`examples/*_full_demo.c`）以及主机可运行单元测试。
