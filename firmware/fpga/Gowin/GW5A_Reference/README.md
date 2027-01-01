# Gowin (高云半导体) Arora-V GW5A-25K/60K/138K ADS1299 FPGA Reference

- Vendor: **Gowin (高云半导体)**
- Family: **Arora-V GW5A-25K/60K/138K**
- EDA Toolchain: **Gowin EDA**
- Status: **Reference** (shared RTL + top-level 49-byte CRC-16 UART streaming demo simulated with Icarus Verilog)
- Selection note: 高云 22nm Arora-V 爆款系列（Tang Primer 25K / Tang Mega 60K/138K）

## Files

- `rtl/ads1299_spi_master.v`: SPI Mode 1 (CPOL=0, CPHA=1) master
- `rtl/ads1299_controller.v`: opaque byte transaction controller (owns CS, zero ADS1299 register policy)
- `rtl/frame_parser.v`: 27-byte ADS1299-8 status + 8x24-bit frame unpacker
- `examples/ads1299_fpga_demo_top.v`: complete top-level POR/DRDY acquisition + hardware CRC-16 49-byte packetizer + UART TX demo
- `examples/ads1299_fpga_demo_tb.v`: self-checking Verilog testbench verifying SPI Mode 1 capture, sign extension, and CRC-16
- `constraints/pins.cst`: vendor-format pin constraint template
