<p align="center">
  <img src="../assets/images/cartoon/04-hardware-targets-241.jpg" alt="One ADS1299 Core Across 241 Hardware Targets" width="100%">
</p>

# Firmware

Host-link communication is isolated in [`transport/`](transport/). MCU ports
only adapt SPI, GPIO, DRDY and timing; they must not own UART, USB, BLE, Wi-Fi,
Ethernet or LSL protocol policy.

All embedded acquisition code lives here.

## Three-layer rule

- `core_driver/` — controller-independent ADS1299 code shared by every platform.
- `mcu/` — thin MCU hardware ports, minimum examples and integration records.
- `fpga/` — vendor-neutral RTL interfaces, constraint templates and testbenches.
- `common/` — shared embedded utilities such as the packet encoder.
- `transport/` — callback-based UART/USB/BLE/network transport boundary.

ADS1299 register, command, field and configuration behavior must exist only in
`core_driver/ads1299`. MCU ports own SPI/GPIO/DRDY/delay callbacks; FPGA RTL
transports opaque bytes and parses frames. Examples only demonstrate the call
sequence. Vendor SDKs, startup files, linker scripts and generated middleware
remain external.

## Platform quality levels

- **Planned** — roadmap only.
- **Reference / Example / Compatible** — increasing integration maturity with
  no implied clean build.
- **Compiles** — a documented clean toolchain build exists.
- **Bench-tested** — real ADS1299 hardware verified.
- **24h-tested** — long-duration acquisition verified.

Every visible target must have complete maintenance metadata and an honest
status. A `Reference` port template is allowed; an empty directory or invented
hardware/build result is not.

## Maintainer checks

```bash
python3 tests/validate_mcu_catalog.py
python3 tests/validate_fpga_ecosystem.py
python3 tests/validate_transport_layer.py
python3 tests/validate_mcu_bindings.py
python3 tests/validate_all_full_demos.py
```

Cross-platform edits are maintained through the generators under `tools/`
(`maintain_ads1299_ecosystem.py`, `add_china_popular_targets.py`,
`upgrade_mcu_templates.py`, `generate_full_demos.py`), keeping all **210 MCU/RISC-V**
targets, **25 FPGA** packages (15 ranked + 10 domestic extensions), **6 Rockchip
Linux** targets, and **6 transport backends** consistent without drift.
The continuous rank index is `ecosystem_catalog.json` / `ECOSYSTEM_100.md`.

## Linux 算力板扩展入口

[linux_compute/](linux_compute/README.md) 独立维护 Rockchip 等 Linux 算力板的
ADS1299 接入实现（`RK3288`、`RK3399`、`RK3566`、`RK3568`、`RK3576`、`RK3588`），
与 `mcu/`、`fpga/` 并列，每款均包含 Linux spidev/gpiochip 驱动、`board_config.h`
契约单测与完整命令行采集/仿真示例 `ads1299_linux_demo.c`。
