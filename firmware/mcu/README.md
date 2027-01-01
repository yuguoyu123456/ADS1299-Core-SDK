<p align="center">
  <img src="../../assets/images/cartoon/04-hardware-targets-241.jpg" alt="210 MCU and RISC-V ADS1299 Targets" width="100%">
</p>

# ADS1299 MCU & RISC-V Port Ecosystem

本目录共包含 **210 个 MCU / RISC-V / SoC / DSP 目标目录**：
- **1–100 核心排名清单中的 85 个目标**：[`catalog.json`](catalog.json)
- **101–200 扩展清单（100 个目标）**：[`ECOSYSTEM_101_200.md`](ECOSYSTEM_101_200.md) / [`catalog_101_200.json`](catalog_101_200.json)
- **201–225 国产热门高出货量扩展清单（25 个目标）**：[`catalog_china_popular.json`](catalog_china_popular.json)（覆盖沁恒 WCH、兆易创新 GD32、先楫 HPMicro、合宙 AirM2M、武汉芯源 CW32、联盛德 W801、雅特力、小华、普冉、宏晶 AI8051U、博流、算能 Milk-V、嘉楠 K230）

全部 **210 个芯片目录** 均提供完整 6 阶段端到端应用示例 `examples/*_full_demo.c`（内置 `-DADS1299_DEMO_HOST_SIMULATION` 虚拟 ADS1299-8 仿真模式），159 个绑定目标同时提供 `board_ads1299_config.h`、`board_ads1299_binding.{h,c}`、厂商真实 SDK 可选适配层、5 套渐进示例及 3 套主机单元测试。

Linux compute-board support is maintained separately in
[Linux compute boards](../linux_compute/README.md), covering six Rockchip SoC
families (`RK3288`, `RK3399`, `RK3566`, `RK3568`, `RK3576`, `RK3588`).

This tree is the hardware-adaptation layer between the controller-independent
ADS1299 Core and a user's official MCU SDK project. It is not a vendor-SDK
mirror and does not contain product firmware.

## Three-layer boundary

1. `firmware/core_driver/ads1299/` owns commands, registers, fields,
   configuration, channel/BIAS/SRB/lead-off behavior, frames and conversion.
2. Each MCU `ads1299_port/` owns only SPI, GPIO, CS, DRDY, RESET, PWDN, START
   and delay callbacks. Host transports remain outside the ADS1299 logic.
3. Each `examples/main_ads1299.c` shows only the minimum Core call sequence.

Port source must never define or rewrite ADS1299 register bits. The structural
validator enforces this rule.

## Ranked coverage and quality tiers

- Ranks 1-20: Tier A core platforms; prioritize complete ports, examples, tests and capability analysis.
- Ranks 21-60: Tier B important ecosystems; maintain ports, examples and integration documentation.
- Ranks 61-70 and 86-100: Tier C extensions; maintain honest templates and architecture notes.
- Ranks 71-85 are FPGA/CPLD and therefore live under `firmware/fpga/`.

This directory contains 85 maintained MCU/SoC/DSP packages. Concrete but
uncompiled ports are `Reference`; entries without a sufficiently identified
public SDK/device remain `Planned`.

Every maintained MCU target contains:

```text
README.md                  platform_info.yaml
capability.md              integration.md
version.md                 validation.md
ads1299_port/              examples/main_ads1299.c
board/pinmap.md            tests/
```

## Vendor SDK policy

Do not commit full SDKs, CMSIS/HAL trees, startup code, linker scripts, IDE
caches or middleware. Install the official SDK externally, add Core plus the
small target port, and implement `board_ads1299_hal()` with that SDK. Reference
sources and licenses must be recorded before importing any third-party code.

## Validation

Allowed states are `Planned`, `Reference`, `Example`, `Compatible`, `Compiles`,
`Bench-tested` and `24h-tested`. No state implies a higher one.

```bash
python tests/validate_mcu_catalog.py
```

The generated maintenance packages are reproducible with
`python tools/maintain_ads1299_ecosystem.py`; edit that source of truth when a
cross-platform schema change is required.
