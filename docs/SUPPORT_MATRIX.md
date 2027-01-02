# Platform support matrix

The machine-readable sources of truth are
[`firmware/mcu/catalog.json`](../firmware/mcu/catalog.json),
[`firmware/mcu/catalog_101_200.json`](../firmware/mcu/catalog_101_200.json),
and [`firmware/mcu/catalog_china_popular.json`](../firmware/mcu/catalog_china_popular.json).
Directory presence, compilation, and hardware validation are separate claims.

## Compile-evidenced MCU targets (14 targets)

| Vendor | Target | Toolchain evidence | Hardware state |
|---|---|---|---|
| STMicroelectronics | `01_STMicroelectronics/STM32H743` | STM32CubeH7 / PlatformIO CI | not bench-tested |
| STMicroelectronics | `01_STMicroelectronics/STM32F407` | STM32CubeF4 / PlatformIO CI | not bench-tested |
| Espressif | `02_Espressif/ESP32S3` | ESP-IDF CI workflow | not bench-tested |
| Espressif | `02_Espressif/ESP32-C2` | `esp32c2-native.yml` ESP-IDF CI | not bench-tested |
| Espressif | `02_Espressif/ESP32-C3` | `esp32c3-native.yml` ESP-IDF CI | not bench-tested |
| Espressif | `02_Espressif/ESP32-C5` | `esp32c5-native.yml` ESP-IDF CI | not bench-tested |
| Espressif | `02_Espressif/ESP32-H2` | `esp32h2-native.yml` ESP-IDF CI | not bench-tested |
| Espressif | `02_Espressif/ESP32-P4` | `esp32p4-native.yml` ESP-IDF CI | not bench-tested |
| Nordic | `07_Nordic/nRF52840` | NCS v3.4.0 LTS CI | not bench-tested |
| Nordic | `07_Nordic/nRF5340` | NCS v3.4.0 LTS CI | not bench-tested |
| Raspberry Pi | `10_RaspberryPi/RP2040` | Pico SDK 2.3.0 CI | not bench-tested |
| Raspberry Pi | `10_RaspberryPi/RP2350` | Pico SDK 2.3.0 CI | not bench-tested |
| GigaDevice | `11_GigaDevice/GD32F450` | pinned PlatformIO/SPL CI | not bench-tested |
| WCH | `12_WCH/CH32V307` | pinned PlatformIO/NoneOS CI | not bench-tested |

Within the 85 ranked MCU targets in [`firmware/mcu/catalog.json`](../firmware/mcu/catalog.json),
9 are `Compiles`, 65 are `Reference`, and 11 are `Planned`. Across all **210 MCU/RISC-V targets**,
14 are `Compiles`, 185 are `Reference` / `Compatible`, and 11 are `Planned`. The unified rank source is
[`firmware/ecosystem_catalog.json`](../firmware/ecosystem_catalog.json).

## Status vocabulary

Only these values may appear: `Planned`, `Reference`, `Example`, `Compatible`,
`Compiles`, `Bench-tested`, `24h-tested`.

- `Compiles` requires an exact SDK/compiler version and reproducible clean log.
- `Bench-tested` requires real ADS1299 ID, internal-test and frame evidence.
- `24h-tested` additionally requires continuous loss/CRC/error statistics.

Run `python3 tests/validate_mcu_catalog.py` to check structure, schema v2 metadata, status consistency,
and the rule that Port source contains no ADS1299 register/configuration logic across all 210 MCUs.

## FPGA reference packages (25 targets)

| Vendor | Reference family | Constraint format | Current state |
|---|---|---|---|
| AMD Xilinx | Zynq-7000, Zynq UltraScale+, Artix-7, Kintex-7 | XDC | Reference |
| Intel FPGA | Cyclone V, Cyclone IV, MAX 10 | QSF | Reference |
| Lattice | ECP5, Certus-NX | LPF | Reference |
| Microchip FPGA | PolarFire | PDC | Reference |
| Pango Micro | PGL22G, PGL50H, PG2L100H | FDC | Reference |
| Gowin / Tang | GW1N, GW1NSR, GW2A, GW5A, Tang GW series | CST | Reference |
| Anlogic | EG4, EF2, PH1A | ADC | Reference |
| Fudan Micro | FMQL, JFM7K | XDC | Reference |
| CME Jingwei | HME-M7 | SDC | Reference |
| Efinix | Titanium | SDC | Reference |

All **25 FPGA packages** share the identical vendor-neutral RTL, self-checking testbench, and non-blocking top-level 49-byte CRC-16 UART streaming demo (`examples/ads1299_fpga_demo_top.v` + `ads1299_fpga_demo_tb.v`), all verified with Icarus Verilog.

## Extended MCU/RISC-V, Linux SBC & Transport Verification

- **MCU/RISC-V total**: **210 target directories**. Every target includes a host-executable 6-stage demo (`examples/*_full_demo.c`); 159 targets also include validated fail-closed board bindings, opt-in vendor SDK adapters, 5 progressive examples, and 3 host contract tests.
- **Linux Compute (`firmware/linux_compute/`, 8 SBC families)**:
  - Rockchip (`RK3288`, `RK3399`, `RK3566`, `RK3568`, `RK3576`, `RK3588`)
  - Raspberry Pi (`BCM2711_BCM2712` for Pi 4B / Pi 5 / CM4 / CM5)
  - NVIDIA Jetson (`Orin_Nano_NX` for Orin Nano / Orin NX / AGX Orin)
  Each includes Linux GPIO v2 + v1 fallback `spidev`/`gpiochip` userspace driver, board-config contract tests, `probe`, and `ads1299_linux_demo`.
- **Embedded DSP & Transport (`firmware/common/dsp/`, `firmware/transport/`)**: C11 zero-heap SPSC ring buffer, DF2T 50/60 Hz notch & bandpass biquads, AC lead-off impedance estimator, Goertzel SSVEP, linear LDA, plus UART (`>= 230400` baud), USB, BLE, Wi-Fi, Ethernet, and LSL adapters.

Run the full host verification suite:

```bash
python3 tools/sdk_doctor.py --quick
python3 tests/validate_mcu_bindings.py
python3 tests/validate_all_full_demos.py
```
