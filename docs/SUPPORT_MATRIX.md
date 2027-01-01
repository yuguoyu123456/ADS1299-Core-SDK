# Platform support matrix

The machine-readable source of truth is
[`firmware/mcu/catalog.json`](../firmware/mcu/catalog.json). Directory presence,
compilation and hardware validation are separate claims.

## Compile-evidenced targets

| Vendor | Target | Toolchain evidence | Hardware state |
|---|---|---|---|
| STMicroelectronics | `01_STMicroelectronics/STM32F407` | STM32CubeF4 / PlatformIO | not bench-tested |
| Espressif | `02_Espressif/ESP32S3` | ESP-IDF CI history | not bench-tested |
| Nordic | `07_Nordic/nRF52840` | NCS v3.4.0 LTS CI history | not bench-tested |
| Nordic | `07_Nordic/nRF5340` | NCS v3.4.0 LTS CI history | not bench-tested |
| Raspberry Pi | `10_RaspberryPi/RP2040` | Pico SDK 2.3.0 CI history | not bench-tested |
| Raspberry Pi | `10_RaspberryPi/RP2350` | Pico SDK 2.3.0 CI history | not bench-tested |
| GigaDevice | `11_GigaDevice/GD32F450` | pinned PlatformIO/SPL | not bench-tested |
| WCH | `12_WCH/CH32V307` | pinned PlatformIO/NoneOS | not bench-tested |

In addition, 66 targets are `Reference` and 11 are `Planned`. Their maintained
port contract, documentation and tests exist, but no clean vendor-toolchain
build is claimed. The unified rank source is
[`firmware/ecosystem_catalog.json`](../firmware/ecosystem_catalog.json).

## Status vocabulary

Only these values may appear: `Planned`, `Reference`, `Example`, `Compatible`,
`Compiles`, `Bench-tested`, `24h-tested`.

- `Compiles` requires an exact SDK/compiler version and reproducible clean log.
- `Bench-tested` requires real ADS1299 ID, internal-test and frame evidence.
- `24h-tested` additionally requires continuous loss/CRC/error statistics.

Run `python tests/validate_mcu_catalog.py` to check structure, status consistency
and the rule that Port source contains no ADS1299 register/configuration logic.

## FPGA reference packages (ranks 71-85)

| Vendor | Reference family | Constraint format | Current state |
|---|---|---|---|
| AMD Xilinx | Zynq-7000, Zynq UltraScale+, Artix-7, Kintex-7 | XDC | Reference |
| Intel FPGA | Cyclone V, Cyclone IV, MAX 10 | QSF | Reference |
| Lattice | ECP5, Certus-NX | LPF | Reference |
| Microchip FPGA | PolarFire | PDC | Reference |
| Gowin / Tang | GW1N, GW2A, Tang GW series | CST | Reference |
| Anlogic | EG4 | ADC | Reference |
| Efinix | Titanium | SDC | Reference |

All **25 FPGA packages** (15 ranked 71–85 plus 10 domestic extensions in [`firmware/fpga/catalog_china_popular.json`](../firmware/fpga/catalog_china_popular.json): Pango Micro `PGL22G`/`PGL50H`/`PG2L100H`, Gowin `GW5A`/`GW1NSR`, Anlogic `EF2`/`PH1A`, Fudan Micro `FMQL`/`JFM7K`, CME Jingwei `HME_M7`) share the identical vendor-neutral RTL, self-checking testbench, and top-level 49-byte CRC-16 UART streaming demo (`examples/ads1299_fpga_demo_top.v` + `ads1299_fpga_demo_tb.v`), all verified with Icarus Verilog.

## Extended MCU/RISC-V, Linux SBC & Transport Verification

- **MCU/RISC-V total**: **210 target directories** (85 ranked + 100 101–200 extensions + 25 popular domestic MCU/RISC-V targets in [`firmware/mcu/catalog_china_popular.json`](../firmware/mcu/catalog_china_popular.json)). Every single target includes a host-executable 6-stage demo (`examples/*_full_demo.c`); 159 targets also include validated fail-closed board bindings, opt-in vendor SDK adapters, 5 progressive examples, and 3 host contract tests.
- **Linux Compute (`firmware/linux_compute/Rockchip/`)**: 6 Rockchip SoCs (`RK3288`, `RK3399`, `RK3566`, `RK3568`, `RK3576`, `RK3588`) with board-config contract tests and CLI acquisition/simulation demos (`ads1299_linux_demo.c`).
- **Transport backends (`firmware/transport/`)**: UART, USB, BLE, Wi-Fi, Ethernet C adapters (`tests/c/test_ads1299_transport_backends.c`) and host LSL bridge (`lsl/ads1299_lsl_bridge.py`).

Run the full host verification suite:

```bash
python3 tests/validate_mcu_catalog.py
python3 tests/validate_fpga_ecosystem.py
python3 tests/validate_transport_layer.py
python3 tests/validate_mcu_bindings.py
python3 tests/validate_all_full_demos.py
```
