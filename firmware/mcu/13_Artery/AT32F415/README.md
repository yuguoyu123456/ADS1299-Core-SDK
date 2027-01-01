# AT32F415 ADS1299 Port

Global ecosystem rank: **217**. Status: **Planned**. Tier C. Hardware validation is not implied.

## Platform

- Vendor: Artery
- Family / MCU: AT32F415 / AT32F415
- Architecture: Arm Cortex-M4 (150 MHz)
- Reference board: Select an official AT32F415 evaluation board
- Official environment: AT32F415 Firmware Library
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

## 国产热门高出货量扩展型号（编号 217）

- 选型说明：高性价比带 USB OTG 的热门国产 M4 MCU
- 内核架构：Arm Cortex-M4 (150 MHz)
- 官方 SDK：AT32F415 Firmware Library
- 官方入口：[产品资料页](https://www.arterychip.com/en/product/AT32F415.jsp)

本目录已包含严格分层的 `ads1299_port/`、板级配置契约 `board/board_ads1299_config.h`、
失闭绑定层 `board/board_ads1299_binding.c`、官方 SDK 可选适配层、5 套渐进式联调示例、
完整 6 阶段端到端案例 Demo（`examples/*_full_demo.c`）以及主机可运行单元测试。
