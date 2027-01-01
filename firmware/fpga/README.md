<p align="center">
  <img src="../../assets/images/cartoon/04-hardware-targets-241.jpg" alt="25 Verilog FPGA ADS1299 Targets" width="100%">
</p>

# ADS1299 FPGA interface layer

Ranks 71-85 are FPGA/CPLD interfaces and remain separate from MCU ports.

## Verilog RTL sources

The FPGA reference packages contain **Verilog RTL (`.v`) source code** for the ADS1299 digital acquisition path. This is a hardware-description implementation, separate from the MCU C driver.

Each reference package includes the same core Verilog structure:

```text
rtl/
├── ads1299_spi_master.v      # ADS1299 SPI Mode-1 byte engine
├── ads1299_controller.v      # ADS1299 transaction / acquisition controller
└── frame_parser.v            # 4/6/8-channel ADS1299 frame parser

tb/
└── simulation_tb.v           # self-checking Verilog testbench
```

The Verilog RTL is intentionally vendor-neutral so the same acquisition logic can be reused across supported FPGA families while vendor-specific constraints and integration files remain inside each platform package.

Presence of Verilog source does not by itself imply synthesis, timing closure, board-level verification or hardware validation. Those claims require explicit validation evidence.

| Rank | Vendor | Family | Package | Status |
|---:|---|---|---|---|
| 71 | AMD Xilinx | Zynq-7000 | `AMD_Xilinx/Zynq7000_Reference` | Reference |
| 72 | AMD Xilinx | Zynq UltraScale+ | `AMD_Xilinx/ZynqUltraScalePlus_Reference` | Reference |
| 73 | AMD Xilinx | Artix-7 | `AMD_Xilinx/Artix7_Reference` | Reference |
| 74 | AMD Xilinx | Kintex-7 | `AMD_Xilinx/Kintex7_Reference` | Reference |
| 75 | Intel FPGA | Cyclone V | `Intel_Altera/CycloneV_Reference` | Reference |
| 76 | Intel FPGA | Cyclone IV | `Intel_Altera/CycloneIV_Reference` | Reference |
| 77 | Intel FPGA | MAX 10 | `Intel_Altera/MAX10_Reference` | Reference |
| 78 | Lattice | ECP5 | `Lattice/ECP5_Reference` | Reference |
| 79 | Lattice | Certus-NX | `Lattice/CertusNX_Reference` | Reference |
| 80 | Microchip FPGA | PolarFire | `Microchip_FPGA/PolarFire_Reference` | Reference |
| 81 | Gowin | GW1N | `Gowin/GW1N_Reference` | Reference |
| 82 | Gowin | GW2A | `Gowin/GW2A_Reference` | Reference |
| 83 | Anlogic | EG4 | `Anlogic/EG4_Reference` | Reference |
| 84 | Tang FPGA | GW series | `Tang_FPGA/GW_Series_Reference` | Reference |
| 85 | Efinix | Titanium | `Efinix/Titanium_Reference` | Reference |

## Domestic Popular FPGA Extensions (`catalog_china_popular.json`)

| Vendor | Family | Package | Constraint | Status |
|---|---|---|---|---|
| Pango Micro (紫光同创) | Logos PGL22G | `Pango_Micro/PGL22G_Reference` | `.fdc` | Reference |
| Pango Micro (紫光同创) | Logos PGL50H | `Pango_Micro/PGL50H_Reference` | `.fdc` | Reference |
| Pango Micro (紫光同创) | Logos-2 PG2L100H | `Pango_Micro/PG2L100H_Reference` | `.fdc` | Reference |
| Gowin (高云半导体) | Arora-V GW5A | `Gowin/GW5A_Reference` | `.cst` | Reference |
| Gowin (高云半导体) | LittleBee GW1NSR | `Gowin/GW1NSR_Reference` | `.cst` | Reference |
| Anlogic (安路科技) | ELF2 EF2L45 | `Anlogic/EF2_Reference` | `.adc` | Reference |
| Anlogic (安路科技) | PHOENIX PH1A90 | `Anlogic/PH1A_Reference` | `.adc` | Reference |
| Fudan Micro (复旦微电子) | FMQL45T PSOC | `Fudan_Micro/FMQL_Reference` | `.xdc` | Reference |
| Fudan Micro (复旦微电子) | JFM7K325T | `Fudan_Micro/JFM7K_Reference` | `.xdc` | Reference |
| CME Jingwei (京微齐力) | HME-M7 | `CME_Jingwei/HME_M7_Reference` | `.pdc` | Reference |

Every one of the **25 FPGA packages** contains the identical vendor-neutral Mode-1 SPI byte engine,
transaction controller, 4/6/8-channel frame parser, self-checking RTL testbench (`tb/simulation_tb.v`),
AND a complete end-to-end top-level acquisition + hardware CRC-16 49-byte packetizer + UART TX demo
(`examples/ads1299_fpga_demo_top.v` + `examples/ads1299_fpga_demo_tb.v`), all verified in Icarus Verilog simulation.

Register definitions and configuration policy remain in `core_driver/ads1299`.
Physical synthesis, timing closure, and hardware bench testing remain separate per-board steps.
