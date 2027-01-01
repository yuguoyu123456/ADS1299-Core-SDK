# Gowin (高云半导体) LittleBee GW1NSR-4C ADS1299 FPGA Reference

- Vendor: **Gowin (高云半导体)**
- Family: **LittleBee GW1NSR-4C**
- EDA Toolchain: **Gowin EDA**
- Status: **Reference** (shared RTL + top-level 49-byte CRC-16 UART streaming demo simulated with Icarus Verilog)
- Selection note: 高云小蜜蜂系列内置 Cortex-M3 硬核与 PSRAM（Tang Nano 4K 等热门开发板）

## Files

- `rtl/ads1299_spi_master.v`: SPI Mode 1 (CPOL=0, CPHA=1) master
- `rtl/ads1299_controller.v`: opaque byte transaction controller (owns CS, zero ADS1299 register policy)
- `rtl/frame_parser.v`: 27-byte ADS1299-8 status + 8x24-bit frame unpacker
- `examples/ads1299_fpga_demo_top.v`: complete top-level POR/DRDY acquisition + hardware CRC-16 49-byte packetizer + UART TX demo
- `examples/ads1299_fpga_demo_tb.v`: self-checking Verilog testbench verifying SPI Mode 1 capture, sign extension, and CRC-16
- `constraints/pins.cst`: vendor-format pin constraint template
