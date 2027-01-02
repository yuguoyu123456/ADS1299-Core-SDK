# WCH QingKe RISC-V MCU Reference Projects

This directory contains ADS1299-Core-SDK ports, board contracts, and end-to-end demos for **10 WCH QingKe RISC-V & BLE RISC-V microcontrollers**.

## Compile-Evidenced Flagship Target

- [`CH32V307/`](CH32V307/) — CH32V30x / QingKe V4F RISC-V (WCH NoneOS SDK via pinned PlatformIO in [`.github/workflows/ch32-reference.yml`](../../../.github/workflows/ch32-reference.yml))

## Additional WCH RISC-V & BLE Targets

- [`CH32V203/`](CH32V203/) — Mainstream QingKe V4B RISC-V general-purpose MCU
- [`CH32V208/`](CH32V208/) — QingKe V4C RISC-V with integrated BLE 5.3 + Ethernet MAC
- [`CH32V317/`](CH32V317/) — QingKe V4F RISC-V with integrated 10/100M Ethernet PHY
- [`CH32V103/`](CH32V103/) — QingKe V3A RISC-V USB host/device MCU
- [`CH32V003/`](CH32V003/) — Ultra-compact QingKe V2A RISC-V entry node
- [`CH32X035/`](CH32X035/) — QingKe V4C RISC-V with USB PD / FS device
- [`CH32L103/`](CH32L103/) — Low-power QingKe V4C RISC-V for battery-powered EEG nodes
- [`CH582/`](CH582/) & [`CH592/`](CH592/) — QingKe V4A RISC-V wireless BLE 5.x wearable SoCs

Every target implements SPI Mode 1 (`CPOL=0, CPHA=1`, MSB-first, software `CS`), strict port layering over `firmware/core_driver/ads1299/`, and a host-verified 6-stage `examples/*_full_demo.c`.
