# Arora-V GW5A-25K/60K/138K Integration Guide

1. Create a new project in Gowin EDA targeting your exact Arora-V GW5A-25K/60K/138K part/package.
2. Add `rtl/*.v` and `examples/ads1299_fpga_demo_top.v` as top-level.
3. Fill physical pins in `constraints/pins.cst` matching your board schematic (3.3V/1.8V I/O bank check).
4. Verify SPI Mode 1 timing (CPOL=0, CPHA=1) and connect `uart_tx` to `pc_tools/python/serial_reader.py`.
