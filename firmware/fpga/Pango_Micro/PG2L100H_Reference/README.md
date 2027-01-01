# Pango Micro (紫光同创) Logos-2 PG2L100H ADS1299 FPGA Reference

- Vendor: **Pango Micro (紫光同创)**
- Family: **Logos-2 PG2L100H**
- EDA Toolchain: **Pango Design Suite (PDS)**
- Status: **Reference** (shared RTL + top-level 49-byte CRC-16 UART streaming demo simulated with Icarus Verilog)
- Selection note: 紫光同创 28nm 100K LUT Logos-2 热门国产大容量 FPGA

## Files

- `rtl/ads1299_spi_master.v`: SPI Mode 1 (CPOL=0, CPHA=1) master
- `rtl/ads1299_controller.v`: opaque byte transaction controller (owns CS, zero ADS1299 register policy)
- `rtl/frame_parser.v`: 27-byte ADS1299-8 status + 8x24-bit frame unpacker
- `examples/ads1299_fpga_demo_top.v`: complete top-level POR/DRDY acquisition + hardware CRC-16 49-byte packetizer + UART TX demo
- `examples/ads1299_fpga_demo_tb.v`: self-checking Verilog testbench verifying SPI Mode 1 capture, sign extension, and CRC-16
- `constraints/pins.fdc`: vendor-format pin constraint template
