<p align="center">
  <img src="../assets/images/cartoon/02-bringup-adventure.jpg" alt="5-Step ADS1299 Hardware Bring-Up Adventure" width="100%">
</p>

# Start Here

Welcome to ADS1299-Core-SDK.

If this is your first visit, use this learning path in order:

1. **Understand the hardware** — read the ADS1299 basics and the module pinout.
2. **Connect one ADS1299** — start with a single 8-channel device.
3. **Read the device ID** — prove SPI, CS, RESET and power are correct.
4. **Run the internal test signal** — verify the full ADS1299 digital acquisition path without electrodes.
5. **Stream eight channels to a PC** — use the common packet format and PC tools.
6. **Record a first EEG signal** — only after the internal-test and noise checks pass.
7. **Continue to EEG analysis and BCI** — use `eeg_analysis/` and `bci/`.

## Try a complete demo in 10 seconds (no hardware needed)

Every single MCU (210 models), FPGA (25 models), and Rockchip Linux SBC (6 models) includes an executable end-to-end demo:

```bash
# 1. Generate a synthetic 49-byte ADS1299 alpha-wave dataset and inspect it
python3 datasets/eeg/generate_synthetic_ads1299_dataset.py --paradigm alpha --seconds 4 --out-prefix /tmp/alpha
python3 pc_tools/python/packet_replay.py /tmp/alpha.bin --summary

# 2. Run all 241 MCU, FPGA (Icarus Verilog), and Rockchip Linux full demos
python3 tests/validate_all_full_demos.py
```

## Where should I click?

- I have an STM32 / ESP32 / GD32 / CH32 / HPMicro / RP2040 / other MCU → `firmware/mcu/` (210 models)
- I use FPGA (Xilinx / Intel / Lattice / Pango / Gowin / Anlogic / Fudan / CME) → `firmware/fpga/` (25 models)
- I use a Rockchip Linux SBC (`RK3288` ~ `RK3588`) → `firmware/linux_compute/Rockchip/` (6 models)
- I want the ADS1299 driver API → `firmware/core_driver/ads1299/`
- I want UART / USB / BLE / Wi-Fi / Ethernet / LSL streaming → `firmware/transport/`
- I want PC recording / replay / plotting → `pc_tools/`
- I want EEG filtering / PSD / ERP → `eeg_analysis/`
- I want SSVEP / motor imagery / P300 → `bci/`
- I want multi-ADS1299 / 64-channel hardware guidance → `hardware/` and `docs/`
- I want synthetic or public EEG/BCI datasets → `datasets/`
