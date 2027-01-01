# Air001 ADS1299 Port

Global ecosystem rank: **213**. Status: **Planned**. Tier C. Hardware validation is not implied.

## Platform

- Vendor: AirM2M
- Family / MCU: Air001 / Air001
- Architecture: Arm Cortex-M0+
- Reference board: Select an official Air001 evaluation board
- Official environment: Air001 HAL / Arduino / LuatOS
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

## 国产热门高出货量扩展型号（编号 213）

- 选型说明：国内极高出货量超低成本入门级 Cortex-M0+ MCU
- 内核架构：Arm Cortex-M0+
- 官方 SDK：Air001 HAL / Arduino / LuatOS
- 官方入口：[产品资料页](https://wiki.luatos.com/chips/air001/index.html)

本目录已包含严格分层的 `ads1299_port/`、板级配置契约 `board/board_ads1299_config.h`、
失闭绑定层 `board/board_ads1299_binding.c`、官方 SDK 可选适配层、5 套渐进式联调示例、
完整 6 阶段端到端案例 Demo（`examples/*_full_demo.c`）以及主机可运行单元测试。
