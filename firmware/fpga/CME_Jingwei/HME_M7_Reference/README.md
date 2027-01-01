# CME Jingwei (京微齐力) HME-M7 ADS1299 FPGA Reference

- Vendor: **CME Jingwei (京微齐力)**
- Family: **HME-M7**
- EDA Toolchain: **Primace EDA**
- Status: **Reference** (shared RTL + top-level 49-byte CRC-16 UART streaming demo simulated with Icarus Verilog)
- Selection note: 京微齐力国产异构可编程 SoC（FPGA + MCU/RISC-V），面向嵌入式智能采集

## Files

- `rtl/ads1299_spi_master.v`: SPI Mode 1 (CPOL=0, CPHA=1) master
- `rtl/ads1299_controller.v`: opaque byte transaction controller (owns CS, zero ADS1299 register policy)
- `rtl/frame_parser.v`: 27-byte ADS1299-8 status + 8x24-bit frame unpacker
- `examples/ads1299_fpga_demo_top.v`: complete top-level POR/DRDY acquisition + hardware CRC-16 49-byte packetizer + UART TX demo
- `examples/ads1299_fpga_demo_tb.v`: self-checking Verilog testbench verifying SPI Mode 1 capture, sign extension, and CRC-16
- `constraints/pins.pdc`: vendor-format pin constraint template
