# Maintenance Record — 2027-01-01 Full-Stack Ecosystem Refresh

## Summary

Comprehensive firmware, CI, host tooling, dataset, hardware reference, and documentation refresh across `ADS1299-Core-SDK`.

## Key Changes

1. **Defect fixes in existing MCU ports & CI**
   - Fixed `CC1312R7` progressive examples (`make_hal` argument mismatch), SimpleLink adapter callback signatures and `ads1299_platform_pin_t` mapping, and `test_board_binding.c` parameter types.
   - Fixed 12 NXP MCU `examples/input_short.c` files calling nonexistent `ads1299_configure_input_short()` -> `ads1299_configure_input_short_test()`.
   - Added `srcFilter` excluding `*_selftest.c` in `firmware/core_driver/ads1299/library.json` and `firmware/common/data_packet/library.json` (fixes PlatformIO `gd32-reference` multiple-`main` linker failure).
   - Updated `firmware/mcu/12_WCH/CH32V307/platformio.ini` `platform-ch32v` pin to match current `framework-wch-noneos-sdk` linker template.
   - Updated `.github/workflows/core-ci.yml` to compile/run `test_ads1299_transport_backends.c`, pass `-I$target_dir/board`, and execute `validate_mcu_bindings.py` + `validate_all_full_demos.py`.
2. **133 scaffold MCU targets upgraded + 25 popular domestic MCU/RISC-V targets added (210 total)**
   - Added validated board config contracts, fail-closed bindings, opt-in vendor SDK adapters, 5 progressive examples, 3 host tests, and SDK build docs across all scaffold MCUs and 25 new domestic targets (WCH, GD32, HPMicro, AirM2M, WHXY CW32, WinnerMicro, Artery, HDSC, Puya, STC AI8051U, Bouffalo, Milk-V/Sophgo, Kendryte K230).
   - Added complete 6-stage end-to-end demo (`examples/*_full_demo.c`) to every one of the 210 MCU targets.
3. **10 popular domestic FPGA targets added + verified Verilog end-to-end demos across all 25 FPGAs**
   - Added Pango Micro (`PGL22G`, `PGL50H`, `PG2L100H`), Gowin (`GW5A`, `GW1NSR`), Anlogic (`EF2`, `PH1A`), Fudan Micro (`FMQL`, `JFM7K`), and CME Jingwei (`HME_M7`).
   - Added synthesizable top-level acquisition + hardware CRC-16 49-byte packetizer + UART TX demo (`examples/ads1299_fpga_demo_top.v`) and self-checking testbench (`examples/ads1299_fpga_demo_tb.v`) to all 25 FPGA packages, verified with Icarus Verilog.
4. **Transport backends, Rockchip Linux CLI demos, Hardware specs, Datasets & PC Replay**
   - Implemented UART, USB, BLE, Wi-Fi, Ethernet C adapters + `lsl/ads1299_lsl_bridge.py` + unit test suite.
   - Added `ads1299_linux_demo.c` and `tests/test_board_config.c` across all 6 Rockchip Linux SoCs (`RK3288` ~ `RK3588`).
   - Filled out `hardware/{ads1299_core_module,multi_ads1299,accessories}/README.md`, `datasets/{eeg,bci}/`, `datasets/eeg/generate_synthetic_ads1299_dataset.py`, and `pc_tools/python/packet_replay.py`.

## Verification Evidence

- `tests/validate_mcu_bindings.py`: 159 targets, 477 host tests PASS, 795 progressive examples compile cleanly (`-Wall -Wextra -Werror`).
- `tests/validate_all_full_demos.py`: 210 MCU demos PASS, 25 FPGA Verilog demos PASS, 6 Rockchip Linux CLI demos PASS.
- `tests/run_fpga_reference_testbenches.py`: 25/25 FPGA reference testbenches PASS.
- `tests/c/test_ads1299*.c`: all 12 core, packet, transport, and transport-backend C tests PASS.
- End-to-end data pipeline check: `generate_synthetic_ads1299_dataset.py` -> `packet_replay.py` -> `ads1299_lsl_bridge.py --dry-run` PASS.
