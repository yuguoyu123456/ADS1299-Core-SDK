# NVIDIA Jetson Orin Nano / Orin NX — Linux `spidev` + `gpiochip` ADS1299 Package

Userspace C11 port (`spidev` Mode 1 + Linux GPIO v2/v1 `gpiochip`), fail-closed 40-pin board configuration contract, and full CLI acquisition/simulation utility (`ads1299_linux_demo.c`) for **NVIDIA Jetson Orin Nano / Orin NX**.

## Quick Verification

```bash
make check
./build/jetson_orin_ads1299_demo --simulate --mode full --frames 32 --out /tmp/jetson_orin.bin --csv /tmp/jetson_orin.csv
```
