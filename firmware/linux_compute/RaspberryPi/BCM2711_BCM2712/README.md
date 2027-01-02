# Raspberry Pi 4B / Raspberry Pi 5 (BCM2711 / BCM2712) — Linux `spidev` + `gpiochip` ADS1299 Package

Userspace C11 port (`spidev` Mode 1 + Linux GPIO v2/v1 `gpiochip`), fail-closed 40-pin board configuration contract, and full CLI acquisition/simulation utility (`ads1299_linux_demo.c`) for **Raspberry Pi 4B / Raspberry Pi 5 (BCM2711 / BCM2712)**.

## Quick Verification

```bash
make check
./build/rpi_ads1299_demo --simulate --mode full --frames 32 --out /tmp/rpi.bin --csv /tmp/rpi.csv
```
