---
name: Platform / Board verification report
about: Submit a new MCU/FPGA port request or bench-test verification report
title: "[platform] "
labels: enhancement
---

## Target details
- Vendor & exact part number:
- Board / revision:
- Official SDK / compiler / EDA toolchain & version:

## Verification level
- [ ] Target toolchain build (`Compiles`)
- [ ] Real ADS1299 silicon ID + internal test + input short (`Bench-tested`)
- [ ] Continuous 24h capture with CRC/sequence stats (`24h-tested`)

## Wiring & SPI configuration
- SPI mode: Mode 1 (CPOL=0, CPHA=1), MSB-first, software CS
- SCLK frequency:
- Pin map (`SCLK`, `MOSI`, `MISO`, `CS`, `DRDY`, `RESET`, `PWDN`, `START`):

## Evidence (build log, ID output, or waveform plot)
