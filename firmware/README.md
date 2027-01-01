<p align="center">
  <img src="../assets/images/cartoon/04-hardware-targets-241.jpg" alt="One ADS1299 Core Across 241 Hardware Targets" width="100%">
</p>

# Firmware

All embedded, FPGA, and Linux userspace acquisition code lives under `firmware/`.

## Three-Layer Architecture

| Directory | Responsibility |
|---|---|
| [`core_driver/ads1299/`](core_driver/ads1299/) | Hardware-independent ADS1299-4/6/8 register, command, BIAS, lead-off, and frame decoding logic |
| [`common/data_packet/`](common/data_packet/) | Canonical 49-byte CRC-16/CCITT packet encoder and decoder |
| [`transport/`](transport/) | Non-blocking transport contract plus UART, USB, BLE, Wi-Fi, Ethernet, and LSL adapters |
| [`mcu/`](mcu/) | 210 MCU & RISC-V targets (`ads1299_port/`, board configs/bindings, SDK adapters, progressive examples, `*_full_demo.c`) |
| [`fpga/`](fpga/) | 25 Verilog FPGA packages (SPI Mode-1 master, frame parser, 49-byte CRC-16 UART top-level demo, testbenches) |
| [`linux_compute/`](linux_compute/) | 6 Rockchip Linux SBCs (`RK3288`–`RK3588`) `spidev`/`gpiochip` drivers, contract tests, and CLI demos |

ADS1299 register definitions and acquisition policy exist **only** in `core_driver/ads1299/`. MCU ports own SPI, GPIO, DRDY, and microsecond delay callbacks; FPGA RTL transports bytes and parses frames; transport backends move encoded packets without touching ADS1299 registers.

## Validation Status Vocabulary

- `Planned` — structured directory, port contract, and host-verified demo; target vendor-SDK build pending.
- `Reference` — vendor-neutral RTL or reference integration with simulation/host verification.
- `Compiles` — clean build verified with the documented vendor toolchain.
- `Bench-tested` — verified on real ADS1299 hardware.
- `24h-tested` — continuous 24-hour capture verified with loss and CRC statistics.

## Maintainer Checks

```bash
python3 tests/validate_mcu_catalog.py
python3 tests/validate_fpga_ecosystem.py
python3 tests/validate_transport_layer.py
python3 tests/validate_mcu_bindings.py
python3 tests/validate_all_full_demos.py
```

Cross-platform catalog definitions live in [`ecosystem_catalog.json`](ecosystem_catalog.json) / [`ECOSYSTEM_100.md`](ECOSYSTEM_100.md), [`mcu/catalog_101_200.json`](mcu/catalog_101_200.json), [`mcu/catalog_china_popular.json`](mcu/catalog_china_popular.json), and [`fpga/catalog_china_popular.json`](fpga/catalog_china_popular.json).
