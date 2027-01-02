<p align="center">
  <img src="../../assets/images/cartoon/04-hardware-targets-241.jpg" alt="Linux SBC ADS1299 Targets" width="100%">
</p>

# Linux Compute & Single-Board Computer (SBC) Targets

Directory role: **Catalog**

Userspace C11 ports (`spidev` Mode 1 + Linux GPIO v2/v1 `gpiochip`), fail-closed 40-pin board configuration contracts, and end-to-end CLI acquisition/simulation tools (`ads1299_linux_demo.c`) built directly on top of [`firmware/core_driver/ads1299/`](../core_driver/ads1299/).

## Supported Linux SBC Families (8 Targets)

### Raspberry Pi
- [`RaspberryPi/BCM2711_BCM2712/`](RaspberryPi/BCM2711_BCM2712/README.md) — Raspberry Pi 4B (`BCM2711`) & Raspberry Pi 5 (`BCM2712` / `RP1`)

### NVIDIA Jetson Edge AI
- [`NVIDIA_Jetson/Orin_Nano_NX/`](NVIDIA_Jetson/Orin_Nano_NX/README.md) — Jetson Orin Nano & Jetson Orin NX 40-pin carrier header

### Rockchip SoCs
- [`Rockchip/RK3588/`](Rockchip/RK3588/README.md) — Flagship octa-core SBCs (Orange Pi 5, Radxa Rock 5B)
- [`Rockchip/RK3576/`](Rockchip/RK3576/README.md) — Mid-high AIoT Linux SBCs
- [`Rockchip/RK3568/`](Rockchip/RK3568/README.md) & [`Rockchip/RK3566/`](Rockchip/RK3566/README.md) — Industrial & compact SBCs
- [`Rockchip/RK3399/`](Rockchip/RK3399/README.md) & [`Rockchip/RK3288/`](Rockchip/RK3288/README.md) — Established 64-bit / 32-bit Linux SBCs

## Engineering Boundary & Real-Time Guidance

See [`integration.md`](integration.md) for device-tree `spidev`, Linux GPIO character-device v2/v1 compatibility, software-controlled `CS` requirements, and when to pair a Linux SBC with a dedicated MCU/FPGA front-end for deterministic hard-real-time capture.
