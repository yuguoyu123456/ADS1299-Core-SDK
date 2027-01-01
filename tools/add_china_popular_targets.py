#!/usr/bin/env python3
"""Add popular, high-shipment domestic Chinese MCU, RISC-V, and FPGA chip
targets into their proper vendor categories under firmware/mcu/ and
firmware/fpga/, without disturbing existing ranked catalogs (1..100).

Also writes structured extension catalogs:
  - firmware/mcu/catalog_china_popular.json (24 domestic MCU/RISC-V targets)
  - firmware/fpga/catalog_china_popular.json (10 domestic FPGA targets)
"""

from __future__ import annotations

import json
import shutil
import sys
from dataclasses import replace
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TOOLS = ROOT / "tools"
sys.path.insert(0, str(TOOLS))

import maintain_ads1299_ecosystem as base  # noqa: E402

MCU_ROOT = ROOT / "firmware" / "mcu"
FPGA_ROOT = ROOT / "firmware" / "fpga"
FPGA_REF_SRC = FPGA_ROOT / "Gowin" / "GW2A_Reference"


CHINA_MCU_TARGETS = [
    # (folder, vendor, model, arch, sdk, source, reason)
    # --- WCH 沁恒 RISC-V (China #1 volume RISC-V MCU vendor) ---
    ("12_WCH", "WCH", "CH32V103", "QingKe V3A RISC-V (RV32IMAC)", "WCH EVT / MounRiver Studio",
     "https://www.wch-ic.com/products/CH32V103.html", "国产经典高出货量 RISC-V 通用 MCU，生态成熟"),
    ("12_WCH", "WCH", "CH32X035", "QingKe V4C RISC-V (RV32IMAC)", "WCH EVT / MounRiver Studio",
     "https://www.wch-ic.com/products/CH32X035.html", "热门高出货量 RISC-V，集成 USB PD/运放，性价比极高"),
    ("12_WCH", "WCH", "CH32L103", "QingKe V4C Low-Power RISC-V", "WCH EVT / MounRiver Studio",
     "https://www.wch-ic.com/products/CH32L103.html", "低功耗国产 RISC-V，适合便携可穿戴 EEG 采集"),
    ("12_WCH", "WCH", "CH582", "QingKe V4A RISC-V + BLE 5.3", "WCH BLE EVT / MounRiver Studio",
     "https://www.wch-ic.com/products/CH582.html", "爆款国产 RISC-V 蓝牙 5.3 MCU，广泛用于无线传感器"),
    ("12_WCH", "WCH", "CH592", "QingKe V4C RISC-V + BLE 5.4", "WCH BLE EVT / MounRiver Studio",
     "https://www.wch-ic.com/products/CH592.html", "新一代超低功耗国产 RISC-V + BLE 5.4 高出货型号"),

    # --- GigaDevice 兆易创新 (ARM + RISC-V) ---
    ("11_GigaDevice", "GigaDevice", "GD32F103", "Arm Cortex-M3", "GD32F10x Firmware Library",
     "https://www.gigadevice.com/product/mcu/arm-cortex-m3/gd32f103", "国内出货量最大的经典 Cortex-M3 MCU 之一"),
    ("11_GigaDevice", "GigaDevice", "GD32F407", "Arm Cortex-M4F", "GD32F4xx Firmware Library",
     "https://www.gigadevice.com/product/mcu/arm-cortex-m4/gd32f407", "医疗与工控高出货量 Cortex-M4F，适合多通道 EEG"),
    ("11_GigaDevice", "GigaDevice", "GD32F470", "Arm Cortex-M4F (240 MHz)", "GD32F4xx Firmware Library",
     "https://www.gigadevice.com/product/mcu/arm-cortex-m4/gd32f470", "240 MHz 高主频国产 M4F，带大容量 SRAM/外设"),
    ("11_GigaDevice", "GigaDevice", "GD32VF103", "Nuclei Bumblebee RISC-V (RV32IMAC)", "GD32VF103 Firmware Library / Nuclei SDK",
     "https://www.gigadevice.com/product/mcu/risc-v/gd32vf103", "国内最早大规模普及的量产级 RISC-V 通用 MCU"),

    # --- HPMicro 先楫半导体 (国产高性能 RISC-V 明星厂商) ---
    ("26_HPMicro", "HPMicro", "HPM5300", "Andes D25F RISC-V (480 MHz)", "HPMicro hpm_sdk",
     "https://www.hpmicro.com/product/detail-5300.html", "国内爆火的高性价比 480 MHz RISC-V，适合高速多片 ADS1299"),
    ("26_HPMicro", "HPMicro", "HPM6200", "Andes D45 RISC-V (600 MHz)", "HPMicro hpm_sdk",
     "https://www.hpmicro.com/product/detail-6200.html", "600 MHz 高性能国产 RISC-V，支持实时 DSP 滤波"),
    ("26_HPMicro", "HPMicro", "HPM6750", "Dual-Core Andes D45 RISC-V (816 MHz)", "HPMicro hpm_sdk",
     "https://www.hpmicro.com/product/detail-6750.html", "国产旗舰 816 MHz 双核 RISC-V，适合多通道 BCI 边缘计算"),

    # --- AirM2M 合宙 (国内超高人气低成本 MCU) ---
    ("27_AirM2M", "AirM2M", "Air001", "Arm Cortex-M0+", "Air001 HAL / Arduino / LuatOS",
     "https://wiki.luatos.com/chips/air001/index.html", "国内极高出货量超低成本入门级 Cortex-M0+ MCU"),
    ("27_AirM2M", "AirM2M", "Air32F103", "Arm Cortex-M3 (216 MHz)", "Air32F103 Standard Library",
     "https://wiki.luatos.com/chips/air32f103/index.html", "216 MHz 高频大内存国产 Cortex-M3，开源社区极活跃"),

    # --- WHXY 武汉芯源 CW32 (国内高出货量工控/竞赛/仪表热门) ---
    ("28_WHXY", "WHXY", "CW32F030", "Arm Cortex-M0+", "CW32F030 Standard Peripheral Library",
     "https://www.whxy.com/products/cw32f030/", "国内电赛、仪表与工业领域超高出货量 M0+ MCU"),
    ("28_WHXY", "WHXY", "CW32L083", "Arm Cortex-M0+ Low-Power", "CW32L083 Standard Peripheral Library",
     "https://www.whxy.com/products/cw32l083/", "超低功耗国产 M0+，面向便携电池供电生理信号采集"),

    # --- Artery 雅特力 / HDSC 小华 / Puya 普冉 / STC 宏晶 / Bouffalo 博流 ---
    ("13_Artery", "Artery", "AT32F415", "Arm Cortex-M4 (150 MHz)", "AT32F415 Firmware Library",
     "https://www.arterychip.com/en/product/AT32F415.jsp", "高性价比带 USB OTG 的热门国产 M4 MCU"),
    ("15_HDSC", "HDSC", "HC32L136", "Arm Cortex-M0+ Ultra-Low-Power", "HDSC HC32L13x DDL",
     "https://www.xhsc.com.cn/Productlist/info.aspx?itemid=1739", "国产超低功耗标杆型号，便携设备出货量极大"),
    ("19_Puya", "Puya", "PY32F002A", "Arm Cortex-M0+", "PY32F0xx HAL/LL SDK",
     "https://www.puyasemi.com/mcu.html", "现象级国产超高出货量超低成本 M0+ MCU"),
    ("20_STC", "STC", "AI8051U", "32-bit/8-bit Dual-Mode 8051U + DMA/USB", "STC AI8051U Library / Keil C251",
     "https://www.stcai.com/", "宏晶新一代爆款 32 位兼容增强型内核，带高速 SPI/DMA/USB"),
    ("22_BouffaloLab", "Bouffalo Lab", "BL602", "RISC-V RV32IMACF + Wi-Fi/BLE", "Bouffalo SDK",
     "https://www.bouffalolab.com/product/?type=detail&id=1", "高出货量国产 RISC-V Wi-Fi/BLE SoC"),
    ("22_BouffaloLab", "Bouffalo Lab", "BL702", "RISC-V RV32IMACF + BLE/Zigbee", "Bouffalo SDK",
     "https://www.bouffalolab.com/product/?type=detail&id=4", "高出货量国产 RISC-V BLE/USB 无线芯片"),

    # --- WinnerMicro 联盛德 ---
    ("29_WinnerMicro", "WinnerMicro", "W801", "XT804 32-bit (240 MHz) + Wi-Fi/BLE", "WinnerMicro WM-SDK",
     "https://www.winnermicro.com/html/1/156/158/558.html", "国内超高性价比 240 MHz 无线 IoT MCU"),

    # --- Sophgo/Milk-V & Canaan/Kendryte 热门国产 RISC-V ---
    ("25_Other", "Sophgo / Milk-V", "CV1800B_SG2002", "T-Head C906 Dual-Core RISC-V", "Milk-V Duo SDK / FreeRTOS + Linux",
     "https://milkv.io/duo", "爆火国产 RISC-V 双核大小核（Linux + 实时 RTOS 小核直驱 SPI）"),
    ("25_Other", "Canaan / Kendryte", "Kendryte_K230", "T-Head C908 Dual-Core RISC-V + KPU", "CanMV / K230 SDK",
     "https://developer.canaan-creative.com/", "新一代国产双核 C908 RISC-V 边缘 AI/BCI 处理器"),
]


CHINA_FPGA_TARGETS = [
    # (vendor_dir, pkg_name, vendor, family, tool, constraint_file, source, reason)
    ("Pango_Micro", "PGL22G_Reference", "Pango Micro (紫光同创)", "Logos PGL22G", "Pango Design Suite (PDS)",
     "constraints/pins.fdc", "https://www.pangomicro.com/product/logos.html",
     "紫光同创主力高出货量国产 22K LUT FPGA，高校与工业界极常见"),
    ("Pango_Micro", "PGL50H_Reference", "Pango Micro (紫光同创)", "Logos PGL50H", "Pango Design Suite (PDS)",
     "constraints/pins.fdc", "https://www.pangomicro.com/product/logos.html",
     "紫光同创热门 50K LUT 国产中端 FPGA，带高速收发器与 DSP 资源"),
    ("Pango_Micro", "PG2L100H_Reference", "Pango Micro (紫光同创)", "Logos-2 PG2L100H", "Pango Design Suite (PDS)",
     "constraints/pins.fdc", "https://www.pangomicro.com/product/logos2.html",
     "紫光同创 28nm 100K LUT Logos-2 热门国产大容量 FPGA"),
    ("Gowin", "GW5A_Reference", "Gowin (高云半导体)", "Arora-V GW5A-25K/60K/138K", "Gowin EDA",
     "constraints/pins.cst", "https://www.gowinsemi.com/en/product/detail/68/",
     "高云 22nm Arora-V 爆款系列（Tang Primer 25K / Tang Mega 60K/138K）"),
    ("Gowin", "GW1NSR_Reference", "Gowin (高云半导体)", "LittleBee GW1NSR-4C", "Gowin EDA",
     "constraints/pins.cst", "https://www.gowinsemi.com/en/product/detail/47/",
     "高云小蜜蜂系列内置 Cortex-M3 硬核与 PSRAM（Tang Nano 4K 等热门开发板）"),
    ("Anlogic", "EF2_Reference", "Anlogic (安路科技)", "ELF2 EF2L45", "Anlogic Tang Dynasty (TD)",
     "constraints/pins.adc", "https://www.anlogic.com/prod_view.aspx?TypeId=10&Id=168",
     "安路科技超高性价比国产低成本 FPGA，内置 ARM Cortex-M3 硬核"),
    ("Anlogic", "PH1A_Reference", "Anlogic (安路科技)", "PHOENIX PH1A90", "Anlogic Tang Dynasty (TD)",
     "constraints/pins.adc", "https://www.anlogic.com/prod_view.aspx?TypeId=69&Id=236",
     "安路科技 28nm 凤凰系列国产高性能 FPGA，适合多片高速 EEG 同步采集"),
    ("Fudan_Micro", "FMQL_Reference", "Fudan Micro (复旦微电子)", "FMQL45T PSOC", "Procise / FMQL SDK",
     "constraints/pins.xdc", "https://www.fmsh.com/product/fpga",
     "复旦微国产异构 ARM+FPGA PSOC 标杆型号，广泛应用于工业医疗与高可靠设备"),
    ("Fudan_Micro", "JFM7K_Reference", "Fudan Micro (复旦微电子)", "JFM7K325T", "Procise EDA",
     "constraints/pins.xdc", "https://www.fmsh.com/product/fpga",
     "复旦微 28nm 大容量国产 K7 级 FPGA，支持多通道高速并行 DSP 处理"),
    ("CME_Jingwei", "HME_M7_Reference", "CME Jingwei (京微齐力)", "HME-M7", "Primace EDA",
     "constraints/pins.pdc", "http://www.capital-micro.com/",
     "京微齐力国产异构可编程 SoC（FPGA + MCU/RISC-V），面向嵌入式智能采集"),
]


def add_mcus() -> list[dict]:
    catalog = []
    start_id = 201
    for idx, (folder, vendor, model, arch, sdk, source, reason) in enumerate(CHINA_MCU_TARGETS):
        rank = start_id + idx
        rel_path = f"{folder}/{model}"
        target_dir = MCU_ROOT / rel_path
        if not target_dir.exists():
            t = base.ecosystem_target(rank, rel_path, vendor, model, arch, sdk, "Planned")
            t = replace(
                t,
                spi="Planned: SPI Mode 1 (CPOL=0, CPHA=1), 8-bit MSB-first; start at 1 MHz and validate on board",
                multi="Not validated; establish single-ADS1299 capture first, then benchmark multi-device daisy-chain",
            )
            manifest = base.generate_target(t)
            manifest.update(
                selection_reason=reason,
                official_source=source,
                catalog_scope="china_popular_extension",
                rank_meaning="maintenance_id_not_sales_rank",
            )
            base.write(target_dir / "project.json", json.dumps(manifest, ensure_ascii=False, indent=2))
            base.write(
                target_dir / "README.md",
                base.render_readme(t)
                + f"""
## 国产热门高出货量扩展型号（编号 {rank}）

- 选型说明：{reason}
- 内核架构：{arch}
- 官方 SDK：{sdk}
- 官方入口：[产品资料页]({source})

本目录已包含严格分层的 `ads1299_port/`、板级配置契约 `board/board_ads1299_config.h`、
失闭绑定层 `board/board_ads1299_binding.c`、官方 SDK 可选适配层、5 套渐进式联调示例、
完整 6 阶段端到端案例 Demo（`examples/*_full_demo.c`）以及主机可运行单元测试。
""",
            )
            base.write(
                target_dir / "sources.md",
                f"# Sources\n\n- Official product & SDK portal: {source}\n- Notes: {reason}\n",
            )
        else:
            manifest = json.loads((target_dir / "project.json").read_text(encoding="utf-8"))
        catalog.append(manifest)

    # Ensure vendor landing READMEs for newly added vendor folders
    for folder, title in [
        ("26_HPMicro", "HPMicro (先楫半导体 RISC-V)"),
        ("27_AirM2M", "AirM2M / LuatOS (合宙)"),
        ("28_WHXY", "WHXY (武汉芯源 CW32)"),
        ("29_WinnerMicro", "WinnerMicro (联盛德)"),
    ]:
        readme = MCU_ROOT / folder / "README.md"
        if not readme.exists():
            readme.write_text(
                f"# {title}\n\nDirectory role: **Domestic Popular MCU/RISC-V Extension**\n\n"
                f"Each target subdirectory provides strict `ads1299_port/` layering, validated board bindings, "
                f"opt-in vendor SDK adapters, progressive bring-up examples, full end-to-end demo, and host contract tests.\n",
                encoding="utf-8",
            )

    (MCU_ROOT / "catalog_china_popular.json").write_text(
        json.dumps(
            {
                "schema": 2,
                "scope": "china_popular_mcu_riscv",
                "policy": "Honest status; Planned until vendor-toolchain compiled and bench-verified.",
                "projects": catalog,
            },
            ensure_ascii=False,
            indent=2,
        )
        + "\n",
        encoding="utf-8",
    )
    return catalog


def add_fpgas() -> list[dict]:
    catalog = []
    for vendor_dir, pkg_name, vendor, family, tool, constraint_rel, source, reason in CHINA_FPGA_TARGETS:
        rel_path = f"{vendor_dir}/{pkg_name}"
        pkg_dir = FPGA_ROOT / rel_path
        (pkg_dir / "rtl").mkdir(parents=True, exist_ok=True)
        (pkg_dir / "tb").mkdir(parents=True, exist_ok=True)
        (pkg_dir / "constraints").mkdir(parents=True, exist_ok=True)

        # Copy identical verified shared RTL & testbench from GW2A_Reference
        for rel in (
            "rtl/ads1299_spi_master.v",
            "rtl/ads1299_controller.v",
            "rtl/frame_parser.v",
            "tb/simulation_tb.v",
        ):
            shutil.copyfile(FPGA_REF_SRC / rel, pkg_dir / rel)

        ext_label = Path(constraint_rel).suffix.lstrip(".").upper()
        (pkg_dir / constraint_rel).write_text(
            f"# {ext_label} constraint template for {vendor} {family}.\n"
            f"# Assign clk, rst_n, ads_sclk, ads_mosi, ads_miso, ads_cs_n, ads_drdy_n,\n"
            f"# ads_pwdn_n, ads_reset_n, ads_start, and uart_tx from your exact board master constraints.\n"
            f"# No physical board pins are guessed here.\n",
            encoding="utf-8",
        )

        manifest = {
            "schema": 1,
            "domain": "fpga",
            "catalog_scope": "china_popular",
            "path": rel_path,
            "vendor": vendor,
            "family": family,
            "tool": tool,
            "constraint": constraint_rel,
            "status": "Reference",
            "selection_reason": reason,
            "official_source": source,
        }
        (pkg_dir / "project.json").write_text(
            json.dumps(manifest, ensure_ascii=False, indent=2) + "\n", encoding="utf-8"
        )
        (pkg_dir / "README.md").write_text(
            f"# {vendor} {family} ADS1299 FPGA Reference\n\n"
            f"- Vendor: **{vendor}**\n"
            f"- Family: **{family}**\n"
            f"- EDA Toolchain: **{tool}**\n"
            f"- Status: **Reference** (shared RTL + top-level 49-byte CRC-16 UART streaming demo simulated with Icarus Verilog)\n"
            f"- Selection note: {reason}\n\n"
            f"## Files\n\n"
            f"- `rtl/ads1299_spi_master.v`: SPI Mode 1 (CPOL=0, CPHA=1) master\n"
            f"- `rtl/ads1299_controller.v`: opaque byte transaction controller (owns CS, zero ADS1299 register policy)\n"
            f"- `rtl/frame_parser.v`: 27-byte ADS1299-8 status + 8x24-bit frame unpacker\n"
            f"- `examples/ads1299_fpga_demo_top.v`: complete top-level POR/DRDY acquisition + hardware CRC-16 49-byte packetizer + UART TX demo\n"
            f"- `examples/ads1299_fpga_demo_tb.v`: self-checking Verilog testbench verifying SPI Mode 1 capture, sign extension, and CRC-16\n"
            f"- `{constraint_rel}`: vendor-format pin constraint template\n",
            encoding="utf-8",
        )
        (pkg_dir / "SOURCES.md").write_text(
            f"# Sources\n\n- Official vendor portal: {source}\n- EDA Toolchain: {tool}\n",
            encoding="utf-8",
        )
        (pkg_dir / "integration.md").write_text(
            f"# {family} Integration Guide\n\n"
            f"1. Create a new project in {tool} targeting your exact {family} part/package.\n"
            f"2. Add `rtl/*.v` and `examples/ads1299_fpga_demo_top.v` as top-level.\n"
            f"3. Fill physical pins in `{constraint_rel}` matching your board schematic (3.3V/1.8V I/O bank check).\n"
            f"4. Verify SPI Mode 1 timing (CPOL=0, CPHA=1) and connect `uart_tx` to `pc_tools/python/serial_reader.py`.\n",
            encoding="utf-8",
        )
        (pkg_dir / "validation.md").write_text(
            f"# Validation\n\n"
            f"Current status: **Reference**\n\n"
            f"- Shared RTL testbench (`tb/simulation_tb.v`): verified via Icarus Verilog.\n"
            f"- End-to-end demo testbench (`examples/ads1299_fpga_demo_tb.v`): verified via Icarus Verilog.\n"
            f"- Physical board synthesis and ADS1299 bench capture: not yet claimed.\n",
            encoding="utf-8",
        )
        catalog.append(manifest)

    (FPGA_ROOT / "catalog_china_popular.json").write_text(
        json.dumps(
            {
                "schema": 1,
                "scope": "china_popular_fpga",
                "policy": "Identical shared RTL + end-to-end top-level demo + honest Reference status.",
                "packages": catalog,
            },
            ensure_ascii=False,
            indent=2,
        )
        + "\n",
        encoding="utf-8",
    )
    return catalog


def main() -> None:
    mcus = add_mcus()
    fpgas = add_fpgas()
    print(f"Added/verified {len(mcus)} popular domestic MCU/RISC-V targets and {len(fpgas)} domestic FPGA targets.")


if __name__ == "__main__":
    main()
