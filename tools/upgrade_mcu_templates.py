#!/usr/bin/env python3
"""Upgrade scaffold-only MCU targets in firmware/mcu/ with validated board contracts,
opt-in vendor SDK adapters, progressive bring-up examples, host unit tests, and
SDK build integration recipes.

Rules enforced:
- Never overwrites existing maintained files unless --force is passed.
- Never modifies ads1299_port/ (preserves strict port layering).
- Never changes honest validation status (keeps Planned / TEMPLATE / PLANNED).
- Uses real vendor-specific SDK APIs per MCU family in opt-in adapter units.
"""

from __future__ import annotations

import argparse
import json
import os
import re
from dataclasses import dataclass
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MCU_ROOT = ROOT / "firmware" / "mcu"


@dataclass(frozen=True)
class SdkProfile:
    sdk_slug: str
    sdk_name: str
    build_doc: str
    macro_suffix: str
    header_block: str
    ctx_fields: str
    spi_xfer_body: str
    pin_write_body: str
    pin_read_body: str
    delay_us_body: str
    init_body: str
    build_notes: str


def _c_slug(dir_name: str) -> str:
    slug = re.sub(r"[^a-zA-Z0-9]+", "_", dir_name).strip("_").lower()
    if slug and slug[0].isdigit():
        slug = "mcu_" + slug
    return slug


# ---------------------------------------------------------------------------
# Vendor-accurate SDK adapter profiles (SPI Mode 1: CPOL=0, CPHA=1, MSB-first,
# software-owned CS, strict ads1299_platform_pin_t translation).
# ---------------------------------------------------------------------------

def get_sdk_profile(vendor_dir: str, mcu_name: str) -> SdkProfile:
    m = mcu_name
    v = vendor_dir

    # --- STMicroelectronics ---
    if v == "01_STMicroelectronics":
        if m == "STM8":
            return SdkProfile(
                sdk_slug="stm8_spl",
                sdk_name="STM8 Standard Peripheral Library",
                build_doc="STM8_SPL_BUILD.md",
                macro_suffix="STM8_SPL_ADAPTER",
                header_block='#include "stm8s.h"\n#include "stm8s_spi.h"\n#include "stm8s_gpio.h"',
                ctx_fields="    uint8_t initialized;",
                spi_xfer_body="""    for (size_t i = 0u; i < len; ++i) {
        uint8_t tx_byte = (tx != NULL) ? tx[i] : 0x00u;
        while (SPI_GetFlagStatus(SPI_FLAG_TXE) == RESET) {}
        SPI_SendData(tx_byte);
        while (SPI_GetFlagStatus(SPI_FLAG_RXNE) == RESET) {}
        uint8_t rx_byte = SPI_ReceiveData();
        if (rx != NULL) {
            rx[i] = rx_byte;
        }
    }
    while (SPI_GetFlagStatus(SPI_FLAG_BSY) != RESET) {}
    return 0;""",
                pin_write_body="""    GPIO_TypeDef *port = (GPIO_TypeDef *)(uintptr_t)((uint32_t)raw >> 8);
    GPIO_Pin_TypeDef mask = (GPIO_Pin_TypeDef)(raw & 0xFF);
    if (level) {
        GPIO_WriteHigh(port, mask);
    } else {
        GPIO_WriteLow(port, mask);
    }""",
                pin_read_body="""    GPIO_TypeDef *port = (GPIO_TypeDef *)(uintptr_t)((uint32_t)raw >> 8);
    GPIO_Pin_TypeDef mask = (GPIO_Pin_TypeDef)(raw & 0xFF);
    return (GPIO_ReadInputPin(port, mask) != RESET) ? 1 : 0;""",
                delay_us_body="""    /* Calibrate loop iterations against fMASTER in the target board project. */
    volatile uint32_t cycles = delay_us * 4u;
    while (cycles-- != 0u) {}""",
                init_body="""    SPI_DeInit();
    SPI_Init(SPI_FIRSTBIT_MSB,
             SPI_BAUDRATEPRESCALER_16,
             SPI_MODE_MASTER,
             SPI_CLOCKPOLARITY_LOW,
             SPI_CLOCKPHASE_2EDGE,
             SPI_DATADIRECTION_2LINES_FULLDUPLEX,
             SPI_NSS_SOFT,
             0x07u);
    SPI_Cmd(ENABLE);
    g_ctx.initialized = 1u;""",
                build_notes=(
                    "Use an official STM8 Standard Peripheral Library project (SDCC, Cosmic, or IAR STM8). "
                    "Configure SPI in Master mode, MSB-first, CPOL=0 (`SPI_CLOCKPOLARITY_LOW`), CPHA=1 (`SPI_CLOCKPHASE_2EDGE`), "
                    "with software NSS (`SPI_NSS_SOFT`). Encode board port/pin identifiers into `board_ads1299_config.h`."
                ),
            )
        # STM32 family header selection
        fam_hdr = "stm32_hal_board.h"
        if m.startswith("STM32H7"):
            fam_hdr = "stm32h7xx_hal.h"
        elif m.startswith("STM32L0"):
            fam_hdr = "stm32l0xx_hal.h"
        elif m.startswith("STM32L1"):
            fam_hdr = "stm32l1xx_hal.h"
        elif m.startswith("STM32L4"):
            fam_hdr = "stm32l4xx_hal.h"
        elif m.startswith("STM32L5"):
            fam_hdr = "stm32l5xx_hal.h"
        elif m.startswith("STM32N6"):
            fam_hdr = "stm32n6xx_hal.h"
        elif m.startswith("STM32U0"):
            fam_hdr = "stm32u0xx_hal.h"
        elif m.startswith("STM32WB"):
            fam_hdr = "stm32wbxx_hal.h"
        elif m.startswith("STM32WL"):
            fam_hdr = "stm32wlxx_hal.h"
        return SdkProfile(
            sdk_slug="stm32cube_hal",
            sdk_name="STM32Cube HAL",
            build_doc="STM32CUBE_BUILD.md",
            macro_suffix="STM32CUBE_HAL_ADAPTER",
            header_block=f'#include "{fam_hdr}"\n\n/* Supply board-resolved SPI_HandleTypeDef and GPIO_TypeDef/pin table in project. */\nextern SPI_HandleTypeDef *ads1299_board_get_spi(int32_t instance);\nextern void ads1299_board_gpio_write(int32_t pin_id, int level);\nextern int ads1299_board_gpio_read(int32_t pin_id);',
            ctx_fields="    SPI_HandleTypeDef *hspi;",
            spi_xfer_body="""    if (ctx->hspi == NULL) {
        return -1;
    }
    HAL_StatusTypeDef st;
    if (tx != NULL && rx != NULL) {
        st = HAL_SPI_TransmitReceive(ctx->hspi, (uint8_t *)tx, rx, (uint16_t)len, 100u);
    } else if (tx != NULL) {
        st = HAL_SPI_Transmit(ctx->hspi, (uint8_t *)tx, (uint16_t)len, 100u);
    } else if (rx != NULL) {
        st = HAL_SPI_Receive(ctx->hspi, rx, (uint16_t)len, 100u);
    } else {
        return -1;
    }
    return (st == HAL_OK) ? 0 : -1;""",
            pin_write_body="    ads1299_board_gpio_write(raw, level ? 1 : 0);",
            pin_read_body="    return ads1299_board_gpio_read(raw) ? 1 : 0;",
            delay_us_body="""    uint32_t ms = (delay_us + 999u) / 1000u;
    if (ms > 0u) {
        HAL_Delay(ms);
    }""",
            init_body="""    g_ctx.hspi = ads1299_board_get_spi(cfg->spi_instance);
    if (g_ctx.hspi == NULL) {
        return -3;
    }
    /* Verify SPI Mode 1 (CPOL=0, CPHA=1) and MSB-first in CubeMX SPI init. */
    if (g_ctx.hspi->Init.CLKPolarity != SPI_POLARITY_LOW ||
        g_ctx.hspi->Init.CLKPhase != SPI_PHASE_2EDGE ||
        g_ctx.hspi->Init.FirstBit != SPI_FIRSTBIT_MSB) {
        return -3;
    }""",
            build_notes=(
                f"Generate the {m} project with STM32CubeMX / STM32CubeIDE ({fam_hdr}). "
                "Configure the SPI peripheral for Full-Duplex Master, 8-bit data size, MSB-first, "
                "CPOL=Low (`SPI_POLARITY_LOW`), CPHA=2Edge (`SPI_PHASE_2EDGE`), and Software NSS."
            ),
        )

    # --- NXP Kinetis ---
    if v == "03_NXP":
        return SdkProfile(
            sdk_slug="mcuxpresso",
            sdk_name="NXP MCUXpresso SDK (DSPI)",
            build_doc="MCUXPRESSO_BUILD.md",
            macro_suffix="MCUXPRESSO_ADAPTER",
            header_block='#include "fsl_dspi.h"\n#include "fsl_gpio.h"\n#include "fsl_common.h"\n\nextern SPI_Type *ads1299_board_get_dspi(int32_t instance);\nextern void ads1299_board_gpio_write(int32_t pin_id, int level);\nextern int ads1299_board_gpio_read(int32_t pin_id);',
            ctx_fields="    SPI_Type *base;",
            spi_xfer_body="""    dspi_transfer_t xfer;
    if (ctx->base == NULL) {
        return -1;
    }
    xfer.txData = (uint8_t *)tx;
    xfer.rxData = rx;
    xfer.dataSize = len;
    xfer.configFlags = kDSPI_MasterCtar0 | kDSPI_MasterPcsContinuous;
    return (DSPI_MasterTransferBlocking(ctx->base, &xfer) == kStatus_Success) ? 0 : -1;""",
            pin_write_body="    ads1299_board_gpio_write(raw, level ? 1 : 0);",
            pin_read_body="    return ads1299_board_gpio_read(raw) ? 1 : 0;",
            delay_us_body="    SDK_DelayAtLeastUs(delay_us, SystemCoreClock);",
            init_body="""    g_ctx.base = ads1299_board_get_dspi(cfg->spi_instance);
    if (g_ctx.base == NULL) {
        return -3;
    }""",
            build_notes=(
                f"Use an official NXP MCUXpresso SDK project for {m}. "
                "Configure DSPI master with `kDSPI_ClockPolarityActiveHigh` (CPOL=0), "
                "`kDSPI_ClockPhaseSecondEdge` (CPHA=1), 8-bit MSB-first, and manual GPIO chip select."
            ),
        )

    # --- Texas Instruments ---
    if v == "04_TexasInstruments":
        if m.startswith("CC"):
            return SdkProfile(
                sdk_slug="simplelink",
                sdk_name="TI SimpleLink / TI Drivers",
                build_doc="SIMPLELINK_BUILD.md",
                macro_suffix="SIMPLELINK_ADAPTER",
                header_block='#include <ti/drivers/GPIO.h>\n#include <ti/drivers/SPI.h>\n#include <ti/drivers/dpl/ClockP.h>\n#include "ti_drivers_config.h"',
                ctx_fields="    SPI_Handle spi;",
                spi_xfer_body="""    SPI_Transaction transaction;
    if (ctx->spi == NULL) {
        return -1;
    }
    SPI_Transaction_init(&transaction);
    transaction.count = len;
    transaction.txBuf = (void *)tx;
    transaction.rxBuf = rx;
    return SPI_transfer(ctx->spi, &transaction) ? 0 : -1;""",
                pin_write_body="    GPIO_write((uint_least8_t)raw, level ? 1u : 0u);",
                pin_read_body="    return GPIO_read((uint_least8_t)raw) ? 1 : 0;",
                delay_us_body="    ClockP_usleep(delay_us);",
                init_body="""    SPI_Params params;
    SPI_init();
    GPIO_init();
    SPI_Params_init(&params);
    params.bitRate = cfg->spi_hz;
    params.frameFormat = SPI_POL0_PHA1;
    params.mode = SPI_CONTROLLER;
    params.transferMode = SPI_MODE_BLOCKING;
    g_ctx.spi = SPI_open((uint_least8_t)cfg->spi_instance, &params);
    if (g_ctx.spi == NULL) {
        return -3;
    }""",
                build_notes=(
                    f"Use an official TI SimpleLink SDK project for {m} generated with SysConfig (`ti_drivers_config.h`). "
                    "Configure SPI in controller mode with `SPI_POL0_PHA1` (Mode 1), 8-bit MSB-first, software-controlled CS."
                ),
            )
        if m.startswith("MSPM0"):
            return SdkProfile(
                sdk_slug="mspm0_driverlib",
                sdk_name="TI MSPM0 SDK DriverLib",
                build_doc="MSPM0_SDK_BUILD.md",
                macro_suffix="MSPM0_DRIVERLIB_ADAPTER",
                header_block='#include "ti_msp_dl_config.h"\n\nextern SPI_Regs *ads1299_board_get_spi(int32_t instance);\nextern void ads1299_board_gpio_write(int32_t pin_id, int level);\nextern int ads1299_board_gpio_read(int32_t pin_id);',
                ctx_fields="    SPI_Regs *spi;",
                spi_xfer_body="""    if (ctx->spi == NULL) {
        return -1;
    }
    for (size_t i = 0u; i < len; ++i) {
        uint8_t out_b = (tx != NULL) ? tx[i] : 0x00u;
        DL_SPI_transmitDataBlocking8(ctx->spi, out_b);
        uint8_t in_b = DL_SPI_receiveDataBlocking8(ctx->spi);
        if (rx != NULL) {
            rx[i] = in_b;
        }
    }
    while (DL_SPI_isBusy(ctx->spi)) {}
    return 0;""",
                pin_write_body="    ads1299_board_gpio_write(raw, level ? 1 : 0);",
                pin_read_body="    return ads1299_board_gpio_read(raw) ? 1 : 0;",
                delay_us_body="    delay_cycles(delay_us * (CPUCLK_FREQ / 1000000u));",
                init_body="""    g_ctx.spi = ads1299_board_get_spi(cfg->spi_instance);
    if (g_ctx.spi == NULL) {
        return -3;
    }""",
                build_notes=(
                    f"Use TI MSPM0 SDK and SysConfig (`ti_msp_dl_config.h`) for {m}. "
                    "Configure SPI in Controller mode, Motorola 3-wire (software CS), Mode 1 (`DL_SPI_FRAME_FORMAT_MOTO3_POL0_PHA1`), 8-bit MSB-first."
                ),
            )
        if m.startswith("TM4C"):
            return SdkProfile(
                sdk_slug="tivaware",
                sdk_name="TI TivaWare Peripheral Driver Library",
                build_doc="TIVAWARE_BUILD.md",
                macro_suffix="TIVAWARE_ADAPTER",
                header_block='#include <stdbool.h>\n#include "driverlib/ssi.h"\n#include "driverlib/gpio.h"\n#include "driverlib/sysctl.h"\n\nextern uint32_t ads1299_board_get_ssi_base(int32_t instance);\nextern void ads1299_board_gpio_write(int32_t pin_id, int level);\nextern int ads1299_board_gpio_read(int32_t pin_id);',
                ctx_fields="    uint32_t ssi_base;",
                spi_xfer_body="""    if (ctx->ssi_base == 0u) {
        return -1;
    }
    for (size_t i = 0u; i < len; ++i) {
        uint32_t out_b = (tx != NULL) ? (uint32_t)tx[i] : 0u;
        uint32_t in_b = 0u;
        SSIDataPut(ctx->ssi_base, out_b);
        SSIDataGet(ctx->ssi_base, &in_b);
        if (rx != NULL) {
            rx[i] = (uint8_t)(in_b & 0xFFu);
        }
    }
    while (SSIBusy(ctx->ssi_base)) {}
    return 0;""",
                pin_write_body="    ads1299_board_gpio_write(raw, level ? 1 : 0);",
                pin_read_body="    return ads1299_board_gpio_read(raw) ? 1 : 0;",
                delay_us_body="""    uint32_t loops = (SysCtlClockGet() / 3000000u) * delay_us;
    if (loops == 0u) loops = 1u;
    SysCtlDelay(loops);""",
                init_body="""    g_ctx.ssi_base = ads1299_board_get_ssi_base(cfg->spi_instance);
    if (g_ctx.ssi_base == 0u) {
        return -3;
    }
    SSIDisable(g_ctx.ssi_base);
    SSIConfigSetExpClk(g_ctx.ssi_base, SysCtlClockGet(),
                       SSI_FRF_MOTO_MODE_1, SSI_MODE_MASTER,
                       cfg->spi_hz, 8u);
    SSIEnable(g_ctx.ssi_base);""",
                build_notes=(
                    f"Use TI TivaWare for {m}. Configure SSI in `SSI_FRF_MOTO_MODE_1` (CPOL=0, CPHA=1), "
                    "8-bit data width, master mode, and keep CS as a standard GPIO output."
                ),
            )
        if m == "MSP430":
            return SdkProfile(
                sdk_slug="msp430_driverlib",
                sdk_name="TI MSP430Ware DriverLib",
                build_doc="MSP430WARE_BUILD.md",
                macro_suffix="MSP430_DRIVERLIB_ADAPTER",
                header_block='#include "driverlib.h"\n\nextern uint16_t ads1299_board_get_eusci_base(int32_t instance);\nextern void ads1299_board_gpio_write(int32_t pin_id, int level);\nextern int ads1299_board_gpio_read(int32_t pin_id);',
                ctx_fields="    uint16_t eusci_base;",
                spi_xfer_body="""    if (ctx->eusci_base == 0u) {
        return -1;
    }
    for (size_t i = 0u; i < len; ++i) {
        uint8_t out_b = (tx != NULL) ? tx[i] : 0x00u;
        while (!EUSCI_B_SPI_getInterruptStatus(ctx->eusci_base, EUSCI_B_SPI_TRANSMIT_INTERRUPT)) {}
        EUSCI_B_SPI_transmitData(ctx->eusci_base, out_b);
        while (!EUSCI_B_SPI_getInterruptStatus(ctx->eusci_base, EUSCI_B_SPI_RECEIVE_INTERRUPT)) {}
        uint8_t in_b = EUSCI_B_SPI_receiveData(ctx->eusci_base);
        if (rx != NULL) {
            rx[i] = in_b;
        }
    }
    while (EUSCI_B_SPI_isBusy(ctx->eusci_base)) {}
    return 0;""",
                pin_write_body="    ads1299_board_gpio_write(raw, level ? 1 : 0);",
                pin_read_body="    return ads1299_board_gpio_read(raw) ? 1 : 0;",
                delay_us_body="""    while (delay_us-- != 0u) {
        __delay_cycles(8); /* Calibrate against board MCLK in MHz. */
    }""",
                init_body="""    g_ctx.eusci_base = ads1299_board_get_eusci_base(cfg->spi_instance);
    if (g_ctx.eusci_base == 0u) {
        return -3;
    }""",
                build_notes=(
                    "Use TI MSP430Ware DriverLib in Code Composer Studio. Configure eUSCI_B SPI as 3-pin Master, "
                    "MSB-first, UCCKPL=0 (CPOL=0) and UCCKPH=0 (TI MSP430 clock phase convention matching SPI Mode 1: "
                    "data changed on first edge, captured on second edge)."
                ),
            )
        # TMS320F28379D C2000Ware
        return SdkProfile(
            sdk_slug="c2000ware",
            sdk_name="TI C2000Ware DriverLib",
            build_doc="C2000WARE_BUILD.md",
            macro_suffix="C2000WARE_ADAPTER",
            header_block='#include "driverlib.h"\n#include "device.h"\n\nextern uint32_t ads1299_board_get_spi_base(int32_t instance);',
            ctx_fields="    uint32_t spi_base;",
            spi_xfer_body="""    if (ctx->spi_base == 0u) {
        return -1;
    }
    for (size_t i = 0u; i < len; ++i) {
        uint16_t out_w = (uint16_t)((tx != NULL) ? tx[i] : 0x00u) << 8;
        SPI_writeDataBlockingNonFIFO(ctx->spi_base, out_w);
        uint16_t in_w = SPI_readDataBlockingNonFIFO(ctx->spi_base);
        if (rx != NULL) {
            rx[i] = (uint8_t)(in_w & 0xFFu);
        }
    }
    return 0;""",
            pin_write_body="    GPIO_writePin((uint32_t)raw, level ? 1u : 0u);",
            pin_read_body="    return GPIO_readPin((uint32_t)raw) ? 1 : 0;",
            delay_us_body="    DEVICE_DELAY_US(delay_us);",
            init_body="""    g_ctx.spi_base = ads1299_board_get_spi_base(cfg->spi_instance);
    if (g_ctx.spi_base == 0u) {
        return -3;
    }
    SPI_disableModule(g_ctx.spi_base);
    SPI_setConfig(g_ctx.spi_base, DEVICE_LSPCLK_FREQ,
                  SPI_PROT_POL0PHA1, SPI_MODE_CONTROLLER,
                  cfg->spi_hz, 8u);
    SPI_enableModule(g_ctx.spi_base);""",
            build_notes=(
                "Use TI C2000Ware DriverLib in Code Composer Studio. Note C28x 16-bit char semantics when "
                "interfacing byte-oriented buffers; configure SPI with `SPI_PROT_POL0PHA1` (Mode 1), 8-bit width, "
                "left-aligned TX shift, and software GPIO CS."
            ),
        )

    # --- Renesas ---
    if v == "05_Renesas":
        if m.startswith("RA"):
            return SdkProfile(
                sdk_slug="fsp",
                sdk_name="Renesas FSP",
                build_doc="FSP_BUILD.md",
                macro_suffix="FSP_ADAPTER",
                header_block='#include "hal_data.h"\n\nextern const spi_instance_t *ads1299_board_get_spi(int32_t instance);\nextern void ads1299_board_spi_wait_complete(void);',
                ctx_fields="    const spi_instance_t *spi;",
                spi_xfer_body="""    if (ctx->spi == NULL || ctx->spi->p_api == NULL) {
        return -1;
    }
    fsp_err_t err = ctx->spi->p_api->writeRead(ctx->spi->p_ctrl, tx, rx, (uint32_t)len, SPI_BIT_WIDTH_8_BITS);
    if (err != FSP_SUCCESS) {
        return -1;
    }
    ads1299_board_spi_wait_complete();
    return 0;""",
                pin_write_body="    (void)R_IOPORT_PinWrite(&g_ioport_ctrl, (bsp_io_port_pin_t)raw, level ? BSP_IO_LEVEL_HIGH : BSP_IO_LEVEL_LOW);",
                pin_read_body="""    bsp_io_level_t val = BSP_IO_LEVEL_HIGH;
    (void)R_IOPORT_PinRead(&g_ioport_ctrl, (bsp_io_port_pin_t)raw, &val);
    return (val == BSP_IO_LEVEL_HIGH) ? 1 : 0;""",
                delay_us_body="    R_BSP_SoftwareDelay(delay_us, BSP_DELAY_UNITS_MICROSECONDS);",
                init_body="""    g_ctx.spi = ads1299_board_get_spi(cfg->spi_instance);
    if (g_ctx.spi == NULL || g_ctx.spi->p_api == NULL) {
        return -3;
    }
    if (g_ctx.spi->p_api->open(g_ctx.spi->p_ctrl, g_ctx.spi->p_cfg) != FSP_SUCCESS) {
        return -3;
    }""",
                build_notes=(
                    f"Use Renesas e2 studio + FSP Smart Configurator for {m}. "
                    "Add an `r_spi` (or `r_sci_spi`) stack in Master mode, Clock Polarity Low (CPOL=0), "
                    "Clock Phase Even/Second Edge (CPHA=1), MSB-first, 8-bit, with software GPIO CS via `R_IOPORT`."
                ),
            )
        if m.startswith("RX"):
            return SdkProfile(
                sdk_slug="fit_rspi",
                sdk_name="Renesas RX Driver Package / FIT",
                build_doc="RX_FIT_BUILD.md",
                macro_suffix="RX_FIT_ADAPTER",
                header_block='#include "r_rspi_rx_if.h"\n#include "r_gpio_rx_if.h"\n#include "r_bsp_common.h"\n\nextern rspi_handle_t ads1299_board_get_rspi(int32_t instance);\nextern void ads1299_board_rspi_wait_complete(void);',
                ctx_fields="    rspi_handle_t handle;",
                spi_xfer_body="""    rspi_command_word_t cmd = {0};
    cmd.cpha = RSPI_SPCMD_CPHA_SAMPLE_EVEN;
    cmd.cpol = RSPI_SPCMD_CPOL_IDLE_LO;
    cmd.bit_length = RSPI_SPCMD_BIT_LENGTH_8;
    cmd.bit_order = RSPI_SPCMD_ORDER_MSB_FIRST;
    if (ctx->handle == NULL) {
        return -1;
    }
    if (R_RSPI_SendReceive(ctx->handle, cmd, (void *)tx, (void *)rx, (uint16_t)len) != RSPI_SUCCESS) {
        return -1;
    }
    ads1299_board_rspi_wait_complete();
    return 0;""",
                pin_write_body="    R_GPIO_PinWrite((gpio_port_pin_t)raw, level ? GPIO_LEVEL_HIGH : GPIO_LEVEL_LOW);",
                pin_read_body="    return (R_GPIO_PinRead((gpio_port_pin_t)raw) == GPIO_LEVEL_HIGH) ? 1 : 0;",
                delay_us_body="    R_BSP_SoftwareDelay(delay_us, BSP_DELAY_MICROSECS);",
                init_body="""    g_ctx.handle = ads1299_board_get_rspi(cfg->spi_instance);
    if (g_ctx.handle == NULL) {
        return -3;
    }""",
                build_notes=(
                    f"Use Renesas e2 studio + RX Smart Configurator (FIT `r_rspi_rx` and `r_gpio_rx`) for {m}. "
                    "Configure RSPI Mode 1 (`RSPI_SPCMD_CPOL_IDLE_LO`, `RSPI_SPCMD_CPHA_SAMPLE_EVEN`), 8-bit MSB-first, software CS."
                ),
            )
        if m == "DA1469x":
            return SdkProfile(
                sdk_slug="smartsnippets",
                sdk_name="Renesas SmartSnippets SDK (DA1469x)",
                build_doc="SMARTSNIPPETS_BUILD.md",
                macro_suffix="SMARTSNIPPETS_ADAPTER",
                header_block='#include "ad_spi.h"\n#include "hw_gpio.h"\n#include "hw_clk.h"\n\nextern const ad_spi_controller_conf_t *ads1299_board_get_spi_conf(int32_t instance);',
                ctx_fields="    ad_spi_handle_t spi;",
                spi_xfer_body="""    if (ctx->spi == NULL) {
        return -1;
    }
    return (ad_spi_write_read(ctx->spi, tx, rx, len) == AD_SPI_ERROR_NONE) ? 0 : -1;""",
                pin_write_body="""    HW_GPIO_PORT port = (HW_GPIO_PORT)((uint32_t)raw >> 8);
    HW_GPIO_PIN pin_n = (HW_GPIO_PIN)((uint32_t)raw & 0xFFu);
    if (level) {
        hw_gpio_set_active(port, pin_n);
    } else {
        hw_gpio_set_inactive(port, pin_n);
    }""",
                pin_read_body="""    HW_GPIO_PORT port = (HW_GPIO_PORT)((uint32_t)raw >> 8);
    HW_GPIO_PIN pin_n = (HW_GPIO_PIN)((uint32_t)raw & 0xFFu);
    return hw_gpio_get_pin_status(port, pin_n) ? 1 : 0;""",
                delay_us_body="    hw_clk_delay_usec(delay_us);",
                init_body="""    const ad_spi_controller_conf_t *conf = ads1299_board_get_spi_conf(cfg->spi_instance);
    if (conf == NULL) {
        return -3;
    }
    g_ctx.spi = ad_spi_open(conf);
    if (g_ctx.spi == NULL) {
        return -3;
    }""",
                build_notes=(
                    "Use Renesas SmartSnippets Studio / DA1469x SDK (`ad_spi`, `hw_gpio`). "
                    "Configure SPI master in `HW_SPI_POL_LOW`, `HW_SPI_PHA_MODE_1`, 8-bit word mode, and manual GPIO CS."
                ),
            )
        if m == "Synergy":
            return SdkProfile(
                sdk_slug="ssp",
                sdk_name="Renesas Synergy Software Package (SSP)",
                build_doc="SYNERGY_SSP_BUILD.md",
                macro_suffix="SSP_ADAPTER",
                header_block='#include "hal_data.h"\n\nextern const spi_instance_t *ads1299_board_get_spi(int32_t instance);\nextern void ads1299_board_spi_wait_complete(void);',
                ctx_fields="    const spi_instance_t *spi;",
                spi_xfer_body="""    if (ctx->spi == NULL || ctx->spi->p_api == NULL) {
        return -1;
    }
    if (ctx->spi->p_api->writeRead(ctx->spi->p_ctrl, tx, rx, (uint32_t)len, SPI_BIT_WIDTH_8_BITS) != SSP_SUCCESS) {
        return -1;
    }
    ads1299_board_spi_wait_complete();
    return 0;""",
                pin_write_body="    (void)g_ioport.p_api->pinWrite((ioport_port_pin_t)raw, level ? IOPORT_LEVEL_HIGH : IOPORT_LEVEL_LOW);",
                pin_read_body="""    ioport_level_t val = IOPORT_LEVEL_HIGH;
    (void)g_ioport.p_api->pinRead((ioport_port_pin_t)raw, &val);
    return (val == IOPORT_LEVEL_HIGH) ? 1 : 0;""",
                delay_us_body="    R_BSP_SoftwareDelay(delay_us, BSP_DELAY_UNITS_MICROSECONDS);",
                init_body="""    g_ctx.spi = ads1299_board_get_spi(cfg->spi_instance);
    if (g_ctx.spi == NULL || g_ctx.spi->p_api == NULL) {
        return -3;
    }
    if (g_ctx.spi->p_api->open(g_ctx.spi->p_ctrl, g_ctx.spi->p_cfg) != SSP_SUCCESS) {
        return -3;
    }""",
                build_notes=(
                    "Use Renesas e2 studio + Synergy Software Package (SSP). Configure `r_rspi` or `r_sci_spi` "
                    "for Mode 1 (CPOL=0, CPHA=1), MSB-first, 8-bit transfers with `g_ioport` software CS."
                ),
            )
        # RL78
        return SdkProfile(
            sdk_slug="rl78_sc",
            sdk_name="Renesas RL78 Smart Configurator",
            build_doc="RL78_SC_BUILD.md",
            macro_suffix="RL78_SC_ADAPTER",
            header_block='#include "r_cg_macrodriver.h"\n\nextern int ads1299_rl78_csi_transfer(int32_t instance, const uint8_t *tx, uint8_t *rx, size_t len);\nextern void ads1299_rl78_gpio_write(int32_t pin_id, int level);\nextern int ads1299_rl78_gpio_read(int32_t pin_id);\nextern void ads1299_rl78_delay_us(uint32_t us);',
            ctx_fields="    int32_t instance;",
            spi_xfer_body="    return ads1299_rl78_csi_transfer(ctx->instance, tx, rx, len);",
            pin_write_body="    ads1299_rl78_gpio_write(raw, level ? 1 : 0);",
            pin_read_body="    return ads1299_rl78_gpio_read(raw) ? 1 : 0;",
            delay_us_body="    ads1299_rl78_delay_us(delay_us);",
            init_body="    g_ctx.instance = cfg->spi_instance;",
            build_notes=(
                "Use Renesas RL78 Smart Configurator (CC-RL, LLVM-RL78, or IAR RL78). "
                "Configure CSI (3-wire serial I/O) as Master, MSB-first, 8-bit, Type 2 / Mode 1 timing (CPOL=0, CPHA=1), with GPIO CS."
            ),
        )

    # --- Microchip ---
    if v == "06_Microchip":
        if m.startswith("AVR"):
            return SdkProfile(
                sdk_slug="avr_libc",
                sdk_name="Microchip AVR-Libc / MCC Melody",
                build_doc="AVR_BUILD.md",
                macro_suffix="AVR_ADAPTER",
                header_block='#include <avr/io.h>\n#include <util/delay.h>\n\nextern uint8_t ads1299_avr_spi_exchange(int32_t instance, uint8_t tx_byte);\nextern void ads1299_avr_gpio_write(int32_t pin_id, int level);\nextern int ads1299_avr_gpio_read(int32_t pin_id);',
                ctx_fields="    int32_t instance;",
                spi_xfer_body="""    for (size_t i = 0u; i < len; ++i) {
        uint8_t out_b = (tx != NULL) ? tx[i] : 0x00u;
        uint8_t in_b = ads1299_avr_spi_exchange(ctx->instance, out_b);
        if (rx != NULL) {
            rx[i] = in_b;
        }
    }
    return 0;""",
                pin_write_body="    ads1299_avr_gpio_write(raw, level ? 1 : 0);",
                pin_read_body="    return ads1299_avr_gpio_read(raw) ? 1 : 0;",
                delay_us_body="""    while (delay_us-- != 0u) {
        _delay_us(1.0);
    }""",
                init_body="    g_ctx.instance = cfg->spi_instance;",
                build_notes=(
                    f"Use Microchip MPLAB XC8 or avr-gcc for {m}. Configure hardware SPI in Master mode, "
                    "SPI Mode 1 (`SPI_MODE_1_gc` / CPOL=0, CPHA=1), MSB-first, software GPIO CS."
                ),
            )
        if m == "PIC16_PIC18":
            return SdkProfile(
                sdk_slug="mplab_xc8",
                sdk_name="Microchip MPLAB XC8 / MCC",
                build_doc="MPLAB_XC8_BUILD.md",
                macro_suffix="XC8_ADAPTER",
                header_block='#include <xc.h>\n\nextern uint8_t ads1299_pic_spi_exchange(int32_t instance, uint8_t tx_byte);\nextern void ads1299_pic_gpio_write(int32_t pin_id, int level);\nextern int ads1299_pic_gpio_read(int32_t pin_id);',
                ctx_fields="    int32_t instance;",
                spi_xfer_body="""    for (size_t i = 0u; i < len; ++i) {
        uint8_t out_b = (tx != NULL) ? tx[i] : 0x00u;
        uint8_t in_b = ads1299_pic_spi_exchange(ctx->instance, out_b);
        if (rx != NULL) {
            rx[i] = in_b;
        }
    }
    return 0;""",
                pin_write_body="    ads1299_pic_gpio_write(raw, level ? 1 : 0);",
                pin_read_body="    return ads1299_pic_gpio_read(raw) ? 1 : 0;",
                delay_us_body="""    while (delay_us-- != 0u) {
        __delay_us(1);
    }""",
                init_body="    g_ctx.instance = cfg->spi_instance;",
                build_notes=(
                    "Use MPLAB X + XC8 + MCC for PIC16/PIC18. Verify RAM/ROM budgets before enabling full-channel buffers. "
                    "Configure MSSP/SPI in Master mode, CKP=0 (CPOL=0) and CKE=0 (PIC clock edge matching SPI Mode 1), software CS."
                ),
            )
        # SAM & PIC32 -> MPLAB Harmony v3
        return SdkProfile(
            sdk_slug="harmony3",
            sdk_name="Microchip MPLAB Harmony v3",
            build_doc="HARMONY3_BUILD.md",
            macro_suffix="HARMONY3_ADAPTER",
            header_block='#include <stdbool.h>\n#include "definitions.h"\n\nextern bool ads1299_harmony_spi_write_read(int32_t instance, void *tx, size_t tx_len, void *rx, size_t rx_len);\nextern void ads1299_harmony_gpio_write(int32_t pin_id, int level);\nextern int ads1299_harmony_gpio_read(int32_t pin_id);\nextern void ads1299_harmony_delay_us(uint32_t us);',
            ctx_fields="    int32_t instance;",
            spi_xfer_body="""    bool ok = ads1299_harmony_spi_write_read(ctx->instance, (void *)tx, tx ? len : 0u, rx, rx ? len : 0u);
    return ok ? 0 : -1;""",
            pin_write_body="    ads1299_harmony_gpio_write(raw, level ? 1 : 0);",
            pin_read_body="    return ads1299_harmony_gpio_read(raw) ? 1 : 0;",
            delay_us_body="    ads1299_harmony_delay_us(delay_us);",
            init_body="    g_ctx.instance = cfg->spi_instance;",
            build_notes=(
                f"Use MPLAB X + MPLAB Harmony v3 Configurator for {m}. "
                "Configure the SERCOM/FLEXCOM/SPI PLIB as Host/Master, Mode 1 (CPOL=0, CPHA=1), 8-bit MSB-first, "
                "with manual PORT/PIO chip select."
            ),
        )

    # --- Nordic Semiconductor ---
    if v == "07_Nordic":
        return SdkProfile(
            sdk_slug="nrf_connect",
            sdk_name="Nordic nRF Connect SDK (Zephyr)",
            build_doc="NRF_CONNECT_BUILD.md",
            macro_suffix="NRF_CONNECT_ADAPTER",
            header_block='#include <zephyr/kernel.h>\n#include <zephyr/drivers/spi.h>\n#include <zephyr/drivers/gpio.h>\n\nextern const struct spi_dt_spec *ads1299_board_get_spi(int32_t instance);\nextern const struct gpio_dt_spec *ads1299_board_get_gpio(int32_t pin_id);',
            ctx_fields="    const struct spi_dt_spec *spi;",
            spi_xfer_body="""    if (ctx->spi == NULL || !spi_is_ready_dt(ctx->spi)) {
        return -1;
    }
    struct spi_buf tx_buf = { .buf = (void *)tx, .len = len };
    struct spi_buf rx_buf = { .buf = rx, .len = len };
    struct spi_buf_set tx_set = { .buffers = &tx_buf, .count = (tx != NULL) ? 1u : 0u };
    struct spi_buf_set rx_set = { .buffers = &rx_buf, .count = (rx != NULL) ? 1u : 0u };
    return (spi_transceive_dt(ctx->spi, &tx_set, &rx_set) == 0) ? 0 : -1;""",
            pin_write_body="""    const struct gpio_dt_spec *spec = ads1299_board_get_gpio(raw);
    if (spec != NULL) {
        (void)gpio_pin_set_raw(spec->port, spec->pin, level ? 1 : 0);
    }""",
            pin_read_body="""    const struct gpio_dt_spec *spec = ads1299_board_get_gpio(raw);
    if (spec == NULL) {
        return 1;
    }
    return gpio_pin_get_raw(spec->port, spec->pin) ? 1 : 0;""",
            delay_us_body="    k_busy_wait(delay_us);",
            init_body="""    g_ctx.spi = ads1299_board_get_spi(cfg->spi_instance);
    if (g_ctx.spi == NULL || !spi_is_ready_dt(g_ctx.spi)) {
        return -3;
    }""",
            build_notes=(
                f"Use Nordic nRF Connect SDK (Zephyr + `west build`) for {m}. "
                "Define the SPIM instance in Devicetree with `SPI_WORD_SET(8) | SPI_TRANSFER_MSB | SPI_MODE_CPHA` "
                "(Mode 1: CPOL=0, CPHA=1) and drive CS as an explicit GPIO outside the SPIM driver."
            ),
        )

    # --- Infineon XMC ---
    if v == "08_Infineon":
        return SdkProfile(
            sdk_slug="xmc_lib",
            sdk_name="Infineon XMC Lib / ModusToolbox",
            build_doc="XMC_BUILD.md",
            macro_suffix="XMC_LIB_ADAPTER",
            header_block='#include "xmc_spi.h"\n#include "xmc_gpio.h"\n\nextern XMC_USIC_CH_t *ads1299_board_get_spi(int32_t instance);\nextern void ads1299_board_gpio_write(int32_t pin_id, int level);\nextern int ads1299_board_gpio_read(int32_t pin_id);\nextern void ads1299_board_delay_us(uint32_t us);',
            ctx_fields="    XMC_USIC_CH_t *ch;",
            spi_xfer_body="""    if (ctx->ch == NULL) {
        return -1;
    }
    for (size_t i = 0u; i < len; ++i) {
        uint8_t out_b = (tx != NULL) ? tx[i] : 0x00u;
        XMC_SPI_CH_Transmit(ctx->ch, out_b, XMC_SPI_CH_MODE_STANDARD);
        while ((XMC_SPI_CH_GetStatusFlag(ctx->ch) &
               (XMC_SPI_CH_STATUS_FLAG_RECEIVE_INDICATION |
                XMC_SPI_CH_STATUS_FLAG_ALTERNATIVE_RECEIVE_INDICATION)) == 0u) {}
        XMC_SPI_CH_ClearStatusFlag(ctx->ch,
            XMC_SPI_CH_STATUS_FLAG_RECEIVE_INDICATION |
            XMC_SPI_CH_STATUS_FLAG_ALTERNATIVE_RECEIVE_INDICATION);
        uint8_t in_b = (uint8_t)XMC_SPI_CH_GetReceivedData(ctx->ch);
        if (rx != NULL) {
            rx[i] = in_b;
        }
    }
    return 0;""",
            pin_write_body="    ads1299_board_gpio_write(raw, level ? 1 : 0);",
            pin_read_body="    return ads1299_board_gpio_read(raw) ? 1 : 0;",
            delay_us_body="    ads1299_board_delay_us(delay_us);",
            init_body="""    g_ctx.ch = ads1299_board_get_spi(cfg->spi_instance);
    if (g_ctx.ch == NULL) {
        return -3;
    }""",
            build_notes=(
                f"Use Infineon ModusToolbox or DAVE with XMC Lib for {m}. "
                "Configure USIC/SCB SPI master in Mode 1 (CPOL=0, CPHA=1), 8-bit MSB-first, software-controlled CS."
            ),
        )

    # --- Silicon Labs ---
    if v == "09_SiliconLabs":
        return SdkProfile(
            sdk_slug="gecko_sdk",
            sdk_name="Silicon Labs Gecko / Simplicity SDK",
            build_doc="GECKO_SDK_BUILD.md",
            macro_suffix="GECKO_SDK_ADAPTER",
            header_block='#include "spidrv.h"\n#include "em_gpio.h"\n#include "sl_udelay.h"\n\nextern SPIDRV_Handle_t ads1299_board_get_spidrv(int32_t instance);',
            ctx_fields="    SPIDRV_Handle_t handle;",
            spi_xfer_body="""    if (ctx->handle == NULL) {
        return -1;
    }
    Ecode_t st;
    if (tx != NULL && rx != NULL) {
        st = SPIDRV_MTransferB(ctx->handle, tx, rx, (int)len);
    } else if (tx != NULL) {
        st = SPIDRV_MTransmitB(ctx->handle, tx, (int)len);
    } else if (rx != NULL) {
        st = SPIDRV_MReceiveB(ctx->handle, rx, (int)len);
    } else {
        return -1;
    }
    return (st == ECODE_EMDRV_SPIDRV_OK) ? 0 : -1;""",
            pin_write_body="""    GPIO_Port_TypeDef port = (GPIO_Port_TypeDef)((uint32_t)raw >> 8);
    unsigned int pin_n = (unsigned int)((uint32_t)raw & 0xFFu);
    if (level) {
        GPIO_PinOutSet(port, pin_n);
    } else {
        GPIO_PinOutClear(port, pin_n);
    }""",
            pin_read_body="""    GPIO_Port_TypeDef port = (GPIO_Port_TypeDef)((uint32_t)raw >> 8);
    unsigned int pin_n = (unsigned int)((uint32_t)raw & 0xFFu);
    return GPIO_PinInGet(port, pin_n) ? 1 : 0;""",
            delay_us_body="    sl_udelay_wait(delay_us);",
            init_body="""    g_ctx.handle = ads1299_board_get_spidrv(cfg->spi_instance);
    if (g_ctx.handle == NULL) {
        return -3;
    }""",
            build_notes=(
                f"Use Silicon Labs Simplicity Studio (Gecko SDK / Simplicity SDK) for {m}. "
                "Configure SPIDRV with `spidrvClockMode1` (CPOL=0, CPHA=1), `spidrvBitOrderMsbFirst`, "
                "`spidrvCsControlApplication` (software CS), and `sl_udelay` for microsecond timing."
            ),
        )

    # --- GigaDevice ---
    if v == "11_GigaDevice":
        return SdkProfile(
            sdk_slug="gd32_spl",
            sdk_name="GigaDevice GD32 Firmware Library",
            build_doc="GD32_BUILD.md",
            macro_suffix="GD32_SPL_ADAPTER",
            header_block='#include "gd32_board_spi.h"\n\nextern uint32_t ads1299_board_get_spi(int32_t instance);\nextern void ads1299_board_gpio_write(int32_t pin_id, int level);\nextern int ads1299_board_gpio_read(int32_t pin_id);\nextern void ads1299_board_delay_us(uint32_t us);',
            ctx_fields="    uint32_t spi_periph;",
            spi_xfer_body="""    if (ctx->spi_periph == 0u) {
        return -1;
    }
    for (size_t i = 0u; i < len; ++i) {
        uint8_t out_b = (tx != NULL) ? tx[i] : 0x00u;
        while (RESET == spi_i2s_flag_get(ctx->spi_periph, SPI_FLAG_TBE)) {}
        spi_i2s_data_transmit(ctx->spi_periph, out_b);
        while (RESET == spi_i2s_flag_get(ctx->spi_periph, SPI_FLAG_RBNE)) {}
        uint8_t in_b = (uint8_t)spi_i2s_data_receive(ctx->spi_periph);
        if (rx != NULL) {
            rx[i] = in_b;
        }
    }
    while (SET == spi_i2s_flag_get(ctx->spi_periph, SPI_FLAG_TRANS)) {}
    return 0;""",
            pin_write_body="    ads1299_board_gpio_write(raw, level ? 1 : 0);",
            pin_read_body="    return ads1299_board_gpio_read(raw) ? 1 : 0;",
            delay_us_body="    ads1299_board_delay_us(delay_us);",
            init_body="""    g_ctx.spi_periph = ads1299_board_get_spi(cfg->spi_instance);
    if (g_ctx.spi_periph == 0u) {
        return -3;
    }""",
            build_notes=(
                f"Use the official GigaDevice Firmware Library for {m}. "
                "Configure SPI in `SPI_MASTER`, `SPI_CK_PL_LOW_PH_2EDGE` (Mode 1: CPOL=0, CPHA=1), "
                "`SPI_ENDIAN_MSB`, 8-bit frame, and `SPI_NSS_SOFT`."
            ),
        )

    # --- WCH ---
    if v == "12_WCH":
        return SdkProfile(
            sdk_slug="wch_evt",
            sdk_name="WCH EVT SDK",
            build_doc="WCH_EVT_BUILD.md",
            macro_suffix="WCH_EVT_ADAPTER",
            header_block='#include "debug.h"\n\nextern SPI_TypeDef *ads1299_board_get_spi(int32_t instance);\nextern void ads1299_board_gpio_write(int32_t pin_id, int level);\nextern int ads1299_board_gpio_read(int32_t pin_id);',
            ctx_fields="    SPI_TypeDef *spi;",
            spi_xfer_body="""    if (ctx->spi == NULL) {
        return -1;
    }
    for (size_t i = 0u; i < len; ++i) {
        uint8_t out_b = (tx != NULL) ? tx[i] : 0x00u;
        while (SPI_I2S_GetFlagStatus(ctx->spi, SPI_I2S_FLAG_TXE) == RESET) {}
        SPI_I2S_SendData(ctx->spi, out_b);
        while (SPI_I2S_GetFlagStatus(ctx->spi, SPI_I2S_FLAG_RXNE) == RESET) {}
        uint8_t in_b = (uint8_t)SPI_I2S_ReceiveData(ctx->spi);
        if (rx != NULL) {
            rx[i] = in_b;
        }
    }
    while (SPI_I2S_GetFlagStatus(ctx->spi, SPI_I2S_FLAG_BSY) != RESET) {}
    return 0;""",
            pin_write_body="    ads1299_board_gpio_write(raw, level ? 1 : 0);",
            pin_read_body="    return ads1299_board_gpio_read(raw) ? 1 : 0;",
            delay_us_body="    Delay_Us(delay_us);",
            init_body="""    g_ctx.spi = ads1299_board_get_spi(cfg->spi_instance);
    if (g_ctx.spi == NULL) {
        return -3;
    }""",
            build_notes=(
                f"Use WCH official EVT package in MounRiver Studio (RISC-V GCC) for {m}. "
                "Configure SPI in `SPI_Mode_Master`, `SPI_CPOL_Low`, `SPI_CPHA_2Edge` (Mode 1), "
                "`SPI_FirstBit_MSB`, 8-bit, and `SPI_NSS_Soft`."
            ),
        )

    # --- Artery AT32 ---
    if v == "13_Artery":
        return SdkProfile(
            sdk_slug="at32_spl",
            sdk_name="Artery AT32 Firmware Library",
            build_doc="AT32_BUILD.md",
            macro_suffix="AT32_SPL_ADAPTER",
            header_block='#include "at32_board_spi.h"\n\nextern spi_type *ads1299_board_get_spi(int32_t instance);\nextern void ads1299_board_gpio_write(int32_t pin_id, int level);\nextern int ads1299_board_gpio_read(int32_t pin_id);\nextern void ads1299_board_delay_us(uint32_t us);',
            ctx_fields="    spi_type *spi;",
            spi_xfer_body="""    if (ctx->spi == NULL) {
        return -1;
    }
    for (size_t i = 0u; i < len; ++i) {
        uint8_t out_b = (tx != NULL) ? tx[i] : 0x00u;
        while (spi_i2s_flag_get(ctx->spi, SPI_I2S_TDBE_FLAG) == RESET) {}
        spi_i2s_data_transmit(ctx->spi, out_b);
        while (spi_i2s_flag_get(ctx->spi, SPI_I2S_RDBF_FLAG) == RESET) {}
        uint8_t in_b = (uint8_t)spi_i2s_data_receive(ctx->spi);
        if (rx != NULL) {
            rx[i] = in_b;
        }
    }
    while (spi_i2s_flag_get(ctx->spi, SPI_I2S_BF_FLAG) != RESET) {}
    return 0;""",
            pin_write_body="    ads1299_board_gpio_write(raw, level ? 1 : 0);",
            pin_read_body="    return ads1299_board_gpio_read(raw) ? 1 : 0;",
            delay_us_body="    ads1299_board_delay_us(delay_us);",
            init_body="""    g_ctx.spi = ads1299_board_get_spi(cfg->spi_instance);
    if (g_ctx.spi == NULL) {
        return -3;
    }""",
            build_notes=(
                f"Use the Artery AT32 Firmware Library for {m}. Configure SPI master with "
                "`SPI_CLOCK_POLARITY_LOW` (CPOL=0), `SPI_CLOCK_PHASE_2EDGE` (CPHA=1), "
                "`SPI_FIRST_BIT_MSB`, 8-bit frame, and `SPI_CS_SOFTWARE_MODE`."
            ),
        )

    # --- Geehy APM32 ---
    if v == "14_Geehy":
        return SdkProfile(
            sdk_slug="apm32_sdk",
            sdk_name="Geehy APM32 SDK",
            build_doc="APM32_BUILD.md",
            macro_suffix="APM32_SDK_ADAPTER",
            header_block='#include "apm32_board_spi.h"\n\nextern SPI_T *ads1299_board_get_spi(int32_t instance);\nextern void ads1299_board_gpio_write(int32_t pin_id, int level);\nextern int ads1299_board_gpio_read(int32_t pin_id);\nextern void ads1299_board_delay_us(uint32_t us);',
            ctx_fields="    SPI_T *spi;",
            spi_xfer_body="""    if (ctx->spi == NULL) {
        return -1;
    }
    for (size_t i = 0u; i < len; ++i) {
        uint8_t out_b = (tx != NULL) ? tx[i] : 0x00u;
        while (SPI_I2S_ReadStatusFlag(ctx->spi, SPI_FLAG_TXBE) == RESET) {}
        SPI_I2S_TxData(ctx->spi, out_b);
        while (SPI_I2S_ReadStatusFlag(ctx->spi, SPI_FLAG_RXBNE) == RESET) {}
        uint8_t in_b = (uint8_t)SPI_I2S_RxData(ctx->spi);
        if (rx != NULL) {
            rx[i] = in_b;
        }
    }
    while (SPI_I2S_ReadStatusFlag(ctx->spi, SPI_FLAG_BSY) != RESET) {}
    return 0;""",
            pin_write_body="    ads1299_board_gpio_write(raw, level ? 1 : 0);",
            pin_read_body="    return ads1299_board_gpio_read(raw) ? 1 : 0;",
            delay_us_body="    ads1299_board_delay_us(delay_us);",
            init_body="""    g_ctx.spi = ads1299_board_get_spi(cfg->spi_instance);
    if (g_ctx.spi == NULL) {
        return -3;
    }""",
            build_notes=(
                f"Use the official Geehy APM32 SDK for {m}. Configure SPI master in Mode 1 "
                "(`SPI_CLKPOL_LOW`, `SPI_CLKPHA_2EDGE`), `SPI_FIRSTBIT_MSB`, 8-bit, and software NSS."
            ),
        )

    # --- HDSC HC32 ---
    if v == "15_HDSC":
        return SdkProfile(
            sdk_slug="hc32_ddl",
            sdk_name="HDSC HC32 DDL",
            build_doc="HC32_DDL_BUILD.md",
            macro_suffix="HC32_DDL_ADAPTER",
            header_block='#include "hc32_ll.h"\n\nextern CM_SPI_TypeDef *ads1299_board_get_spi(int32_t instance);\nextern void ads1299_board_gpio_write(int32_t pin_id, int level);\nextern int ads1299_board_gpio_read(int32_t pin_id);',
            ctx_fields="    CM_SPI_TypeDef *spi;",
            spi_xfer_body="""    if (ctx->spi == NULL) {
        return -1;
    }
    int32_t st;
    if (tx != NULL && rx != NULL) {
        st = SPI_TransReceive(ctx->spi, tx, rx, (uint32_t)len, 100000u);
    } else if (tx != NULL) {
        st = SPI_Trans(ctx->spi, tx, (uint32_t)len, 100000u);
    } else if (rx != NULL) {
        st = SPI_Receive(ctx->spi, rx, (uint32_t)len, 100000u);
    } else {
        return -1;
    }
    return (st == LL_OK) ? 0 : -1;""",
            pin_write_body="    ads1299_board_gpio_write(raw, level ? 1 : 0);",
            pin_read_body="    return ads1299_board_gpio_read(raw) ? 1 : 0;",
            delay_us_body="    DDL_DelayUS(delay_us);",
            init_body="""    g_ctx.spi = ads1299_board_get_spi(cfg->spi_instance);
    if (g_ctx.spi == NULL) {
        return -3;
    }""",
            build_notes=(
                f"Use HDSC HC32 DDL for {m}. Configure SPI in `SPI_MASTER`, 3-wire/4-wire software CS, "
                "`SPI_MD_1` (CPOL=0, CPHA=1), `SPI_FIRST_MSB`, 8-bit data width."
            ),
        )

    # --- MindMotion MM32 ---
    if v == "16_MindMotion":
        return SdkProfile(
            sdk_slug="mm32_sdk",
            sdk_name="MindMotion MM32 SDK",
            build_doc="MM32_BUILD.md",
            macro_suffix="MM32_SDK_ADAPTER",
            header_block='#include "mm32_board_spi.h"\n\nextern SPI_TypeDef *ads1299_board_get_spi(int32_t instance);\nextern void ads1299_board_gpio_write(int32_t pin_id, int level);\nextern int ads1299_board_gpio_read(int32_t pin_id);\nextern void ads1299_board_delay_us(uint32_t us);',
            ctx_fields="    SPI_TypeDef *spi;",
            spi_xfer_body="""    if (ctx->spi == NULL) {
        return -1;
    }
    for (size_t i = 0u; i < len; ++i) {
        uint8_t out_b = (tx != NULL) ? tx[i] : 0x00u;
        SPI_SendData(ctx->spi, out_b);
        while (SPI_GetFlagStatus(ctx->spi, SPI_FLAG_TXEPT) == RESET) {}
        while (SPI_GetFlagStatus(ctx->spi, SPI_FLAG_RXAVL) == RESET) {}
        uint8_t in_b = (uint8_t)SPI_ReceiveData(ctx->spi);
        if (rx != NULL) {
            rx[i] = in_b;
        }
    }
    return 0;""",
            pin_write_body="    ads1299_board_gpio_write(raw, level ? 1 : 0);",
            pin_read_body="    return ads1299_board_gpio_read(raw) ? 1 : 0;",
            delay_us_body="    ads1299_board_delay_us(delay_us);",
            init_body="""    g_ctx.spi = ads1299_board_get_spi(cfg->spi_instance);
    if (g_ctx.spi == NULL) {
        return -3;
    }""",
            build_notes=(
                f"Use the MindMotion MM32 SDK for {m}. Configure SPI master in Mode 1 "
                "(`SPI_CPOL_Low`, `SPI_CPHA_2Edge`), `SPI_FirstBit_MSB`, 8-bit, and software NSS."
            ),
        )

    # --- Nationstech N32 ---
    if v == "17_Nationstech":
        return SdkProfile(
            sdk_slug="n32_spl",
            sdk_name="Nationstech N32 Firmware Library",
            build_doc="N32_BUILD.md",
            macro_suffix="N32_SPL_ADAPTER",
            header_block='#include "n32_board_spi.h"\n\nextern SPI_Module *ads1299_board_get_spi(int32_t instance);\nextern void ads1299_board_gpio_write(int32_t pin_id, int level);\nextern int ads1299_board_gpio_read(int32_t pin_id);\nextern void ads1299_board_delay_us(uint32_t us);',
            ctx_fields="    SPI_Module *spi;",
            spi_xfer_body="""    if (ctx->spi == NULL) {
        return -1;
    }
    for (size_t i = 0u; i < len; ++i) {
        uint8_t out_b = (tx != NULL) ? tx[i] : 0x00u;
        while (SPI_I2S_GetStatus(ctx->spi, SPI_I2S_TE_FLAG) == RESET) {}
        SPI_I2S_TransmitData(ctx->spi, out_b);
        while (SPI_I2S_GetStatus(ctx->spi, SPI_I2S_RNE_FLAG) == RESET) {}
        uint8_t in_b = (uint8_t)SPI_I2S_ReceiveData(ctx->spi);
        if (rx != NULL) {
            rx[i] = in_b;
        }
    }
    while (SPI_I2S_GetStatus(ctx->spi, SPI_I2S_BUSY_FLAG) != RESET) {}
    return 0;""",
            pin_write_body="    ads1299_board_gpio_write(raw, level ? 1 : 0);",
            pin_read_body="    return ads1299_board_gpio_read(raw) ? 1 : 0;",
            delay_us_body="    ads1299_board_delay_us(delay_us);",
            init_body="""    g_ctx.spi = ads1299_board_get_spi(cfg->spi_instance);
    if (g_ctx.spi == NULL) {
        return -3;
    }""",
            build_notes=(
                f"Use the Nationstech N32 Firmware Library for {m}. Configure SPI master in Mode 1 "
                "(`SPI_CLKPOL_LOW`, `SPI_CLKPHA_SECOND_EDGE`), `SPI_FB_MSB`, 8-bit, and `SPI_NSS_SOFT`."
            ),
        )

    # --- Nuvoton NuMicro ---
    if v == "18_Nuvoton":
        return SdkProfile(
            sdk_slug="numicro_bsp",
            sdk_name="Nuvoton NuMicro BSP",
            build_doc="NUMICRO_BSP_BUILD.md",
            macro_suffix="NUMICRO_BSP_ADAPTER",
            header_block='#include "NuMicro.h"\n\nextern SPI_T *ads1299_board_get_spi(int32_t instance);\nextern void ads1299_board_gpio_write(int32_t pin_id, int level);\nextern int ads1299_board_gpio_read(int32_t pin_id);',
            ctx_fields="    SPI_T *spi;",
            spi_xfer_body="""    if (ctx->spi == NULL) {
        return -1;
    }
    for (size_t i = 0u; i < len; ++i) {
        uint8_t out_b = (tx != NULL) ? tx[i] : 0x00u;
        while (SPI_GET_TX_FIFO_FULL_FLAG(ctx->spi)) {}
        SPI_WRITE_TX(ctx->spi, out_b);
        while (SPI_GET_RX_FIFO_EMPTY_FLAG(ctx->spi)) {}
        uint8_t in_b = (uint8_t)SPI_READ_RX(ctx->spi);
        if (rx != NULL) {
            rx[i] = in_b;
        }
    }
    while (SPI_IS_BUSY(ctx->spi)) {}
    return 0;""",
            pin_write_body="    ads1299_board_gpio_write(raw, level ? 1 : 0);",
            pin_read_body="    return ads1299_board_gpio_read(raw) ? 1 : 0;",
            delay_us_body="    CLK_SysTickDelay(delay_us);",
            init_body="""    g_ctx.spi = ads1299_board_get_spi(cfg->spi_instance);
    if (g_ctx.spi == NULL) {
        return -3;
    }
    SPI_Open(g_ctx.spi, SPI_MASTER, SPI_MODE_1, 8u, cfg->spi_hz);
    SPI_DisableAutoSS(g_ctx.spi);""",
            build_notes=(
                f"Use the official Nuvoton NuMicro BSP for {m}. Configure `SPI_Open(..., SPI_MASTER, SPI_MODE_1, 8, spi_hz)` "
                "with `SPI_DisableAutoSS` so the shared ADS1299 driver controls CS through GPIO."
            ),
        )

    # --- Puya PY32 ---
    if v == "19_Puya":
        return SdkProfile(
            sdk_slug="py32_hal",
            sdk_name="Puya PY32 HAL",
            build_doc="PY32_HAL_BUILD.md",
            macro_suffix="PY32_HAL_ADAPTER",
            header_block='#include "py32_board_hal.h"\n\nextern SPI_HandleTypeDef *ads1299_board_get_spi(int32_t instance);\nextern void ads1299_board_gpio_write(int32_t pin_id, int level);\nextern int ads1299_board_gpio_read(int32_t pin_id);',
            ctx_fields="    SPI_HandleTypeDef *hspi;",
            spi_xfer_body="""    if (ctx->hspi == NULL) {
        return -1;
    }
    HAL_StatusTypeDef st;
    if (tx != NULL && rx != NULL) {
        st = HAL_SPI_TransmitReceive(ctx->hspi, (uint8_t *)tx, rx, (uint16_t)len, 100u);
    } else if (tx != NULL) {
        st = HAL_SPI_Transmit(ctx->hspi, (uint8_t *)tx, (uint16_t)len, 100u);
    } else if (rx != NULL) {
        st = HAL_SPI_Receive(ctx->hspi, rx, (uint16_t)len, 100u);
    } else {
        return -1;
    }
    return (st == HAL_OK) ? 0 : -1;""",
            pin_write_body="    ads1299_board_gpio_write(raw, level ? 1 : 0);",
            pin_read_body="    return ads1299_board_gpio_read(raw) ? 1 : 0;",
            delay_us_body="""    uint32_t ms = (delay_us + 999u) / 1000u;
    if (ms > 0u) {
        HAL_Delay(ms);
    }""",
            init_body="""    g_ctx.hspi = ads1299_board_get_spi(cfg->spi_instance);
    if (g_ctx.hspi == NULL) {
        return -3;
    }""",
            build_notes=(
                f"Use the Puya PY32 HAL/LL SDK for {m}. Configure SPI master with `SPI_POLARITY_LOW`, "
                "`SPI_PHASE_2EDGE` (Mode 1), `SPI_FIRSTBIT_MSB`, 8-bit, and `SPI_NSS_SOFT`."
            ),
        )

    # --- STC32G ---
    if v == "20_STC":
        return SdkProfile(
            sdk_slug="stc32g",
            sdk_name="STC32G Keil C251 / STC Library",
            build_doc="STC32G_BUILD.md",
            macro_suffix="STC32G_ADAPTER",
            header_block='#include "STC32G.h"\n\nextern uint8_t ads1299_stc_spi_exchange(uint8_t tx_byte);\nextern void ads1299_stc_gpio_write(int32_t pin_id, int level);\nextern int ads1299_stc_gpio_read(int32_t pin_id);\nextern void ads1299_stc_delay_us(uint32_t us);',
            ctx_fields="    uint8_t initialized;",
            spi_xfer_body="""    for (size_t i = 0u; i < len; ++i) {
        uint8_t out_b = (tx != NULL) ? tx[i] : 0x00u;
        uint8_t in_b = ads1299_stc_spi_exchange(out_b);
        if (rx != NULL) {
            rx[i] = in_b;
        }
    }
    return 0;""",
            pin_write_body="    ads1299_stc_gpio_write(raw, level ? 1 : 0);",
            pin_read_body="    return ads1299_stc_gpio_read(raw) ? 1 : 0;",
            delay_us_body="    ads1299_stc_delay_us(delay_us);",
            init_body="    g_ctx.initialized = 1u;",
            build_notes=(
                "Use Keil C251 with the official STC32G headers. Configure SPCTL for Master mode (`MSTR=1`), "
                "SSIG=1 (software CS), MSB-first (`DORD=0`), CPOL=0, CPHA=1 (Mode 1)."
            ),
        )

    # --- Ambiq Apollo ---
    if v == "21_Ambiq":
        return SdkProfile(
            sdk_slug="ambiqsuite",
            sdk_name="AmbiqSuite SDK",
            build_doc="AMBIQSUITE_BUILD.md",
            macro_suffix="AMBIQSUITE_ADAPTER",
            header_block='#include "am_mcu_apollo.h"\n#include "am_util.h"',
            ctx_fields="    void *iom_handle;",
            spi_xfer_body="""    am_hal_iom_transfer_t xfer;
    if (ctx->iom_handle == NULL) {
        return -1;
    }
    xfer.uPeerInfo.ui32SpiChipSelect = 0u;
    xfer.ui32InstrLen = 0u;
    xfer.ui32NumBytes = (uint32_t)len;
    xfer.eDirection = (tx != NULL && rx != NULL) ? AM_HAL_IOM_FULLDUPLEX
                    : (tx != NULL ? AM_HAL_IOM_TX : AM_HAL_IOM_RX);
    xfer.pui32TxBuffer = (uint32_t *)(void *)tx;
    xfer.pui32RxBuffer = (uint32_t *)(void *)rx;
    xfer.bContinue = false;
    xfer.ui8RepeatCount = 0u;
    xfer.ui32PauseCondition = 0u;
    xfer.ui32StatusSetClr = 0u;
    return (am_hal_iom_blocking_transfer(ctx->iom_handle, &xfer) == AM_HAL_STATUS_SUCCESS) ? 0 : -1;""",
            pin_write_body="""    if (level) {
        am_hal_gpio_output_set((uint32_t)raw);
    } else {
        am_hal_gpio_output_clear((uint32_t)raw);
    }""",
            pin_read_body="""    uint32_t val = 1u;
    (void)am_hal_gpio_state_read((uint32_t)raw, AM_HAL_GPIO_INPUT_READ, &val);
    return val ? 1 : 0;""",
            delay_us_body="    am_util_delay_us(delay_us);",
            init_body="""    am_hal_iom_config_t iom_cfg;
    iom_cfg.eInterfaceMode = AM_HAL_IOM_SPI_MODE;
    iom_cfg.ui32ClockFreq = cfg->spi_hz;
    iom_cfg.eSpiMode = AM_HAL_IOM_SPI_MODE_1;
    if (am_hal_iom_initialize((uint32_t)cfg->spi_instance, &g_ctx.iom_handle) != AM_HAL_STATUS_SUCCESS ||
        am_hal_iom_power_ctrl(g_ctx.iom_handle, AM_HAL_SYSCTRL_WAKE, false) != AM_HAL_STATUS_SUCCESS ||
        am_hal_iom_configure(g_ctx.iom_handle, &iom_cfg) != AM_HAL_STATUS_SUCCESS ||
        am_hal_iom_enable(g_ctx.iom_handle) != AM_HAL_STATUS_SUCCESS) {
        return -3;
    }""",
            build_notes=(
                f"Use AmbiqSuite SDK for {m}. Configure IOM in `AM_HAL_IOM_SPI_MODE` with `AM_HAL_IOM_SPI_MODE_1` "
                "(CPOL=0, CPHA=1) and drive CS/RESET/PWDN/START via `am_hal_gpio`."
            ),
        )

    # --- Bouffalo Lab ---
    if v == "22_BouffaloLab":
        return SdkProfile(
            sdk_slug="bouffalo_sdk",
            sdk_name="Bouffalo SDK",
            build_doc="BOUFFALO_SDK_BUILD.md",
            macro_suffix="BOUFFALO_SDK_ADAPTER",
            header_block='#include "bflb_spi.h"\n#include "bflb_gpio.h"\n#include "bflb_mtimer.h"\n\nextern struct bflb_device_s *ads1299_board_get_spi(int32_t instance);\nextern struct bflb_device_s *ads1299_board_get_gpio_dev(void);',
            ctx_fields="    struct bflb_device_s *spi;\n    struct bflb_device_s *gpio;",
            spi_xfer_body="""    if (ctx->spi == NULL) {
        return -1;
    }
    return (bflb_spi_poll_exchange(ctx->spi, tx, rx, len) == 0) ? 0 : -1;""",
            pin_write_body="""    if (ctx->gpio == NULL) {
        return;
    }
    if (level) {
        bflb_gpio_set(ctx->gpio, (uint8_t)raw);
    } else {
        bflb_gpio_reset(ctx->gpio, (uint8_t)raw);
    }""",
            pin_read_body="""    if (ctx->gpio == NULL) {
        return 1;
    }
    return bflb_gpio_read(ctx->gpio, (uint8_t)raw) ? 1 : 0;""",
            delay_us_body="    bflb_mtimer_delay_us(delay_us);",
            init_body="""    struct bflb_spi_config_s spi_cfg;
    g_ctx.spi = ads1299_board_get_spi(cfg->spi_instance);
    g_ctx.gpio = ads1299_board_get_gpio_dev();
    if (g_ctx.spi == NULL || g_ctx.gpio == NULL) {
        return -3;
    }
    spi_cfg.freq = cfg->spi_hz;
    spi_cfg.role = SPI_ROLE_MASTER;
    spi_cfg.mode = SPI_MODE1;
    spi_cfg.data_width = SPI_DATA_WIDTH_8BIT;
    spi_cfg.bit_order = SPI_BIT_MSB;
    spi_cfg.byte_order = SPI_BYTE_LSB;
    spi_cfg.tx_fifo_threshold = 0u;
    spi_cfg.rx_fifo_threshold = 0u;
    bflb_spi_init(g_ctx.spi, &spi_cfg);""",
            build_notes=(
                f"Use the official Bouffalo SDK for {m}. Configure `bflb_spi_init` with `SPI_ROLE_MASTER`, "
                "`SPI_MODE1` (CPOL=0, CPHA=1), `SPI_DATA_WIDTH_8BIT`, `SPI_BIT_MSB`, and software GPIO CS."
            ),
        )

    # --- Realtek ---
    if v == "23_Realtek":
        return SdkProfile(
            sdk_slug="ameba_sdk",
            sdk_name="Realtek Ameba SDK",
            build_doc="AMEBA_SDK_BUILD.md",
            macro_suffix="AMEBA_SDK_ADAPTER",
            header_block='#include "spi_api.h"\n#include "spi_ex_api.h"\n#include "gpio_api.h"\n#include "wait_api.h"\n\nextern spi_t *ads1299_board_get_spi(int32_t instance);\nextern gpio_t *ads1299_board_get_gpio(int32_t pin_id);',
            ctx_fields="    spi_t *spi;",
            spi_xfer_body="""    if (ctx->spi == NULL) {
        return -1;
    }
    for (size_t i = 0u; i < len; ++i) {
        int tx_b = (tx != NULL) ? (int)tx[i] : 0;
        int rx_b = spi_master_write(ctx->spi, tx_b);
        if (rx != NULL) {
            rx[i] = (uint8_t)(rx_b & 0xFF);
        }
    }
    return 0;""",
            pin_write_body="""    gpio_t *pin_obj = ads1299_board_get_gpio(raw);
    if (pin_obj != NULL) {
        gpio_write(pin_obj, level ? 1 : 0);
    }""",
            pin_read_body="""    gpio_t *pin_obj = ads1299_board_get_gpio(raw);
    if (pin_obj == NULL) {
        return 1;
    }
    return gpio_read(pin_obj) ? 1 : 0;""",
            delay_us_body="    wait_us((int)delay_us);",
            init_body="""    g_ctx.spi = ads1299_board_get_spi(cfg->spi_instance);
    if (g_ctx.spi == NULL) {
        return -3;
    }
    spi_format(g_ctx.spi, 8, 1, 0); /* 8-bit, Mode 1 (CPOL=0, CPHA=1), Master */
    spi_frequency(g_ctx.spi, (int)cfg->spi_hz);""",
            build_notes=(
                f"Use the Realtek Ameba SDK for {m}. Configure `spi_format(spi, 8, 1, 0)` (8-bit, Mode 1, Master) "
                "and drive CS/RESET/PWDN/START via `gpio_api`."
            ),
        )

    # --- Toshiba TXZ ---
    if v == "24_Toshiba":
        return SdkProfile(
            sdk_slug="txz_driver",
            sdk_name="Toshiba TXZ+ Peripheral Drivers",
            build_doc="TXZ_BUILD.md",
            macro_suffix="TXZ_DRIVER_ADAPTER",
            header_block='#include "txz_tspi.h"\n#include "txz_gpio.h"\n\nextern tspi_t *ads1299_board_get_tspi(int32_t instance);\nextern void ads1299_board_gpio_write(int32_t pin_id, int level);\nextern int ads1299_board_gpio_read(int32_t pin_id);\nextern void ads1299_board_delay_us(uint32_t us);',
            ctx_fields="    tspi_t *tspi;",
            spi_xfer_body="""    tspi_transmit_t tx_desc = {0};
    tspi_receive_t rx_desc = {0};
    if (ctx->tspi == NULL) {
        return -1;
    }
    tx_desc.tx8.p_data = (uint8_t *)tx;
    tx_desc.tx8.num = (uint32_t)len;
    rx_desc.rx8.p_data = rx;
    rx_desc.rx8.num = (uint32_t)len;
    return (tspi_master_transfer(ctx->tspi, &tx_desc, &rx_desc, 100u) == TXZ_SUCCESS) ? 0 : -1;""",
            pin_write_body="    ads1299_board_gpio_write(raw, level ? 1 : 0);",
            pin_read_body="    return ads1299_board_gpio_read(raw) ? 1 : 0;",
            delay_us_body="    ads1299_board_delay_us(delay_us);",
            init_body="""    g_ctx.tspi = ads1299_board_get_tspi(cfg->spi_instance);
    if (g_ctx.tspi == NULL) {
        return -3;
    }""",
            build_notes=(
                "Use Toshiba TXZ+ Peripheral Drivers (`txz_tspi`, `txz_gpio`). "
                "Configure TSPI master in Mode 1 (CPOL=0, CPHA=1), 8-bit MSB-first, software GPIO CS."
            ),
        )

    # --- HPMicro (先楫半导体 RISC-V) ---
    if v == "26_HPMicro":
        return SdkProfile(
            sdk_slug="hpm_sdk",
            sdk_name="HPMicro hpm_sdk (RISC-V)",
            build_doc="HPM_SDK_BUILD.md",
            macro_suffix="HPM_SDK_ADAPTER",
            header_block='#include "hpm_spi_drv.h"\n#include "hpm_gpio_drv.h"\n#include "hpm_clock_drv.h"\n\nextern SPI_Type *ads1299_board_get_spi(int32_t instance);\nextern void ads1299_board_gpio_write(int32_t pin_id, int level);\nextern int ads1299_board_gpio_read(int32_t pin_id);',
            ctx_fields="    SPI_Type *spi;",
            spi_xfer_body="""    spi_control_config_t ctrl = {0};
    if (ctx->spi == NULL) {
        return -1;
    }
    spi_master_get_default_control_config(&ctrl);
    ctrl.master_config.cmd_enable = false;
    ctrl.master_config.addr_enable = false;
    ctrl.common_config.trans_mode = (tx && rx) ? spi_trans_write_read_together
                                  : (tx ? spi_trans_write_only : spi_trans_read_only);
    hpm_stat_t st = spi_transfer(ctx->spi, &ctrl, NULL, NULL,
                                 (uint8_t *)tx, tx ? (uint32_t)len : 0u,
                                 rx, rx ? (uint32_t)len : 0u);
    return (st == status_success) ? 0 : -1;""",
            pin_write_body="    ads1299_board_gpio_write(raw, level ? 1 : 0);",
            pin_read_body="    return ads1299_board_gpio_read(raw) ? 1 : 0;",
            delay_us_body="    clock_cpu_delay_us(delay_us);",
            init_body="""    g_ctx.spi = ads1299_board_get_spi(cfg->spi_instance);
    if (g_ctx.spi == NULL) {
        return -3;
    }""",
            build_notes=(
                f"Use HPMicro official `hpm_sdk` (RISC-V GCC / Segger Embedded Studio) for {m}. "
                "Configure `spi_format_config_t` with `cpol = spi_sclk_low_idle` (CPOL=0), "
                "`cpha = spi_sclk_sampling_even_clk_edges` (CPHA=1), `lsb = false` (MSB-first), 8-bit, software CS."
            ),
        )

    # --- AirM2M / LuatOS (合宙) ---
    if v == "27_AirM2M":
        return SdkProfile(
            sdk_slug="air_hal",
            sdk_name="AirM2M Official HAL / SDK",
            build_doc="AIRM2M_BUILD.md",
            macro_suffix="AIRM2M_HAL_ADAPTER",
            header_block='#include "air_board_hal.h"\n\nextern SPI_HandleTypeDef *ads1299_board_get_spi(int32_t instance);\nextern void ads1299_board_gpio_write(int32_t pin_id, int level);\nextern int ads1299_board_gpio_read(int32_t pin_id);\nextern void ads1299_board_delay_us(uint32_t us);',
            ctx_fields="    SPI_HandleTypeDef *hspi;",
            spi_xfer_body="""    if (ctx->hspi == NULL) {
        return -1;
    }
    HAL_StatusTypeDef st;
    if (tx != NULL && rx != NULL) {
        st = HAL_SPI_TransmitReceive(ctx->hspi, (uint8_t *)tx, rx, (uint16_t)len, 100u);
    } else if (tx != NULL) {
        st = HAL_SPI_Transmit(ctx->hspi, (uint8_t *)tx, (uint16_t)len, 100u);
    } else if (rx != NULL) {
        st = HAL_SPI_Receive(ctx->hspi, rx, (uint16_t)len, 100u);
    } else {
        return -1;
    }
    return (st == HAL_OK) ? 0 : -1;""",
            pin_write_body="    ads1299_board_gpio_write(raw, level ? 1 : 0);",
            pin_read_body="    return ads1299_board_gpio_read(raw) ? 1 : 0;",
            delay_us_body="    ads1299_board_delay_us(delay_us);",
            init_body="""    g_ctx.hspi = ads1299_board_get_spi(cfg->spi_instance);
    if (g_ctx.hspi == NULL) {
        return -3;
    }""",
            build_notes=(
                f"Use the AirM2M official C SDK for {m}. Configure SPI master in Mode 1 "
                "(`SPI_POLARITY_LOW`, `SPI_PHASE_2EDGE`), `SPI_FIRSTBIT_MSB`, 8-bit, software NSS."
            ),
        )

    # --- WHXY (武汉芯源 CW32) ---
    if v == "28_WHXY":
        return SdkProfile(
            sdk_slug="cw32_spl",
            sdk_name="WHXY CW32 Standard Peripheral Library",
            build_doc="CW32_SPL_BUILD.md",
            macro_suffix="CW32_SPL_ADAPTER",
            header_block='#include "cw32_board_spi.h"\n\nextern SPI_TypeDef *ads1299_board_get_spi(int32_t instance);\nextern void ads1299_board_gpio_write(int32_t pin_id, int level);\nextern int ads1299_board_gpio_read(int32_t pin_id);\nextern void ads1299_board_delay_us(uint32_t us);',
            ctx_fields="    SPI_TypeDef *spi;",
            spi_xfer_body="""    if (ctx->spi == NULL) {
        return -1;
    }
    for (size_t i = 0u; i < len; ++i) {
        uint8_t out_b = (tx != NULL) ? tx[i] : 0x00u;
        while (SPI_GetFlagStatus(ctx->spi, SPI_FLAG_TXE) == RESET) {}
        SPI_SendData(ctx->spi, out_b);
        while (SPI_GetFlagStatus(ctx->spi, SPI_FLAG_RXNE) == RESET) {}
        uint8_t in_b = (uint8_t)SPI_ReceiveData(ctx->spi);
        if (rx != NULL) {
            rx[i] = in_b;
        }
    }
    while (SPI_GetFlagStatus(ctx->spi, SPI_FLAG_BUSY) != RESET) {}
    return 0;""",
            pin_write_body="    ads1299_board_gpio_write(raw, level ? 1 : 0);",
            pin_read_body="    return ads1299_board_gpio_read(raw) ? 1 : 0;",
            delay_us_body="    ads1299_board_delay_us(delay_us);",
            init_body="""    g_ctx.spi = ads1299_board_get_spi(cfg->spi_instance);
    if (g_ctx.spi == NULL) {
        return -3;
    }""",
            build_notes=(
                f"Use the WHXY CW32 Standard Peripheral Library for {m}. Configure SPI in `SPI_Mode_Master`, "
                "`SPI_CPOL_Low`, `SPI_CPHA_2Edge` (Mode 1), `SPI_FirstBit_MSB`, 8-bit, `SPI_NSS_Soft`."
            ),
        )

    # --- WinnerMicro (联盛德 W801) ---
    if v == "29_WinnerMicro":
        return SdkProfile(
            sdk_slug="wm_sdk",
            sdk_name="WinnerMicro WM-SDK",
            build_doc="WM_SDK_BUILD.md",
            macro_suffix="WM_SDK_ADAPTER",
            header_block='#include "wm_hostspi.h"\n#include "wm_gpio.h"\n\nextern void ads1299_board_delay_us(uint32_t us);',
            ctx_fields="    uint8_t initialized;",
            spi_xfer_body="""    if (tx != NULL && rx != NULL) {
        for (size_t i = 0u; i < len; ++i) {
            uint8_t t = tx[i];
            uint8_t r = 0u;
            if (tls_spi_read_with_cmd(&t, 1u, &r, 1u) != TLS_SPI_STATUS_OK) return -1;
            rx[i] = r;
        }
        return 0;
    } else if (tx != NULL) {
        return (tls_spi_write(tx, (uint32_t)len) == TLS_SPI_STATUS_OK) ? 0 : -1;
    } else if (rx != NULL) {
        return (tls_spi_read(rx, (uint32_t)len) == TLS_SPI_STATUS_OK) ? 0 : -1;
    }
    return -1;""",
            pin_write_body="    tls_gpio_write((enum tls_io_name)raw, level ? 1u : 0u);",
            pin_read_body="    return tls_gpio_read((enum tls_io_name)raw) ? 1 : 0;",
            delay_us_body="    ads1299_board_delay_us(delay_us);",
            init_body="""    if (tls_spi_setup(TLS_SPI_MODE_1, TLS_SPI_CS_LOW, cfg->spi_hz) != TLS_SPI_STATUS_OK) {
        return -3;
    }
    g_ctx.initialized = 1u;""",
            build_notes=(
                f"Use WinnerMicro WM-SDK for {m}. Configure `tls_spi_setup(TLS_SPI_MODE_1, ...)` "
                "(CPOL=0, CPHA=1) and drive CS/RESET/PWDN/START via `tls_gpio`."
            ),
        )

    # --- 25_Other (24 specific sub-targets) ---
    if m.startswith("ARM_CortexM"):
        return SdkProfile(
            sdk_slug="cmsis_driver",
            sdk_name="ARM CMSIS-Driver SPI",
            build_doc="CMSIS_DRIVER_BUILD.md",
            macro_suffix="CMSIS_DRIVER_ADAPTER",
            header_block='#include "Driver_SPI.h"\n\nextern ARM_DRIVER_SPI *ads1299_board_get_cmsis_spi(int32_t instance);\nextern void ads1299_board_gpio_write(int32_t pin_id, int level);\nextern int ads1299_board_gpio_read(int32_t pin_id);\nextern void ads1299_board_delay_us(uint32_t us);',
            ctx_fields="    ARM_DRIVER_SPI *drv;",
            spi_xfer_body="""    if (ctx->drv == NULL) {
        return -1;
    }
    int32_t st;
    if (tx != NULL && rx != NULL) {
        st = ctx->drv->Transfer(tx, rx, (uint32_t)len);
    } else if (tx != NULL) {
        st = ctx->drv->Send(tx, (uint32_t)len);
    } else if (rx != NULL) {
        st = ctx->drv->Receive(rx, (uint32_t)len);
    } else {
        return -1;
    }
    if (st != ARM_DRIVER_OK) {
        return -1;
    }
    while (ctx->drv->GetStatus().busy) {}
    return 0;""",
            pin_write_body="    ads1299_board_gpio_write(raw, level ? 1 : 0);",
            pin_read_body="    return ads1299_board_gpio_read(raw) ? 1 : 0;",
            delay_us_body="    ads1299_board_delay_us(delay_us);",
            init_body="""    g_ctx.drv = ads1299_board_get_cmsis_spi(cfg->spi_instance);
    if (g_ctx.drv == NULL) {
        return -3;
    }
    if (g_ctx.drv->Initialize(NULL) != ARM_DRIVER_OK ||
        g_ctx.drv->PowerControl(ARM_POWER_FULL) != ARM_DRIVER_OK ||
        g_ctx.drv->Control(ARM_SPI_MODE_MASTER | ARM_SPI_CPOL0_CPHA1 |
                           ARM_SPI_MSB_LSB | ARM_SPI_SS_MASTER_UNUSED |
                           ARM_SPI_DATA_BITS(8), cfg->spi_hz) != ARM_DRIVER_OK) {
        return -3;
    }""",
            build_notes=(
                f"Use any silicon vendor's CMSIS-Driver pack for {m}. "
                "The adapter configures `ARM_SPI_MODE_MASTER | ARM_SPI_CPOL0_CPHA1 | ARM_SPI_MSB_LSB | "
                "ARM_SPI_SS_MASTER_UNUSED | ARM_SPI_DATA_BITS(8)` with manual GPIO CS."
            ),
        )
    if m.startswith("Atmel_AT"):
        return SdkProfile(
            sdk_slug="avr_libc",
            sdk_name="avr-libc / Microchip AVR Device Pack",
            build_doc="AVR_BUILD.md",
            macro_suffix="AVR_ADAPTER",
            header_block='#include <avr/io.h>\n#include <util/delay.h>\n\nextern void ads1299_avr_gpio_write(int32_t pin_id, int level);\nextern int ads1299_avr_gpio_read(int32_t pin_id);\nextern uint8_t ads1299_avr_spi_exchange(int32_t instance, uint8_t tx_byte);',
            ctx_fields="    int32_t instance;",
            spi_xfer_body="""    for (size_t i = 0u; i < len; ++i) {
        uint8_t out_b = (tx != NULL) ? tx[i] : 0x00u;
        uint8_t in_b = ads1299_avr_spi_exchange(ctx->instance, out_b);
        if (rx != NULL) {
            rx[i] = in_b;
        }
    }
    return 0;""",
            pin_write_body="    ads1299_avr_gpio_write(raw, level ? 1 : 0);",
            pin_read_body="    return ads1299_avr_gpio_read(raw) ? 1 : 0;",
            delay_us_body="""    while (delay_us-- != 0u) {
        _delay_us(1.0);
    }""",
            init_body="    g_ctx.instance = cfg->spi_instance;",
            build_notes=(
                f"Use avr-gcc / avr-libc for {m}. Note tight SRAM/Flash limits on 8-bit AVR devices. "
                "Configure hardware SPI (or USI on ATtiny) in Mode 1 (CPOL=0, CPHA=1), MSB-first, software CS."
            ),
        )
    if m == "Kendryte_K210":
        return SdkProfile(
            sdk_slug="kendryte_sdk",
            sdk_name="Kendryte Standalone SDK",
            build_doc="KENDRYTE_SDK_BUILD.md",
            macro_suffix="KENDRYTE_SDK_ADAPTER",
            header_block='#include "spi.h"\n#include "gpiohs.h"\n#include "sleep.h"',
            ctx_fields="    spi_device_num_t spi_num;",
            spi_xfer_body="""    if (tx != NULL && rx != NULL) {
        spi_receive_data_standard(ctx->spi_num, SPI_CHIP_SELECT_0, tx, len, rx, len);
    } else if (tx != NULL) {
        spi_send_data_standard(ctx->spi_num, SPI_CHIP_SELECT_0, NULL, 0u, tx, len);
    } else if (rx != NULL) {
        spi_receive_data_standard(ctx->spi_num, SPI_CHIP_SELECT_0, NULL, 0u, rx, len);
    } else {
        return -1;
    }
    return 0;""",
            pin_write_body="    gpiohs_set_pin((uint8_t)raw, level ? GPIO_PV_HIGH : GPIO_PV_LOW);",
            pin_read_body="    return (gpiohs_get_pin((uint8_t)raw) == GPIO_PV_HIGH) ? 1 : 0;",
            delay_us_body="    usleep(delay_us);",
            init_body="""    g_ctx.spi_num = (spi_device_num_t)cfg->spi_instance;
    spi_init(g_ctx.spi_num, SPI_WORK_MODE_1, SPI_FF_STANDARD, 8u, 0u);
    spi_set_clk_rate(g_ctx.spi_num, cfg->spi_hz);""",
            build_notes=(
                "Use the Kendryte K210 Standalone SDK. Configure `spi_init(..., SPI_WORK_MODE_1, SPI_FF_STANDARD, 8, 0)` "
                "and route CS/RESET/PWDN/START/DRDY through `fpioa` to `gpiohs` pins."
            ),
        )
    if m == "SiFive_Freedom":
        return SdkProfile(
            sdk_slug="freedom_metal",
            sdk_name="SiFive Freedom E SDK (Freedom Metal)",
            build_doc="FREEDOM_E_SDK_BUILD.md",
            macro_suffix="FREEDOM_METAL_ADAPTER",
            header_block='#include <metal/spi.h>\n#include <metal/gpio.h>\n#include <metal/timer.h>',
            ctx_fields="    struct metal_spi *spi;\n    struct metal_gpio *gpio;\n    struct metal_spi_config spi_cfg;",
            spi_xfer_body="""    if (ctx->spi == NULL) {
        return -1;
    }
    return (metal_spi_transfer(ctx->spi, &ctx->spi_cfg, len, (char *)tx, (char *)rx) == 0) ? 0 : -1;""",
            pin_write_body="""    if (ctx->gpio != NULL) {
        (void)metal_gpio_set_pin(ctx->gpio, (int)raw, level ? 1 : 0);
    }""",
            pin_read_body="""    if (ctx->gpio == NULL) {
        return 1;
    }
    return metal_gpio_get_input_pin(ctx->gpio, (int)raw) ? 1 : 0;""",
            delay_us_body="""    volatile uint32_t spins = delay_us * 16u;
    while (spins-- != 0u) {}""",
            init_body="""    g_ctx.spi = metal_spi_get_device((unsigned int)cfg->spi_instance);
    g_ctx.gpio = metal_gpio_get_device(0u);
    if (g_ctx.spi == NULL || g_ctx.gpio == NULL) {
        return -3;
    }
    metal_spi_init(g_ctx.spi, (int)cfg->spi_hz);
    g_ctx.spi_cfg.protocol = METAL_SPI_SINGLE;
    g_ctx.spi_cfg.polarity = 0;
    g_ctx.spi_cfg.phase = 1;
    g_ctx.spi_cfg.little_endian = 0;
    g_ctx.spi_cfg.cs_active_high = 0;
    g_ctx.spi_cfg.csid = 0;""",
            build_notes=(
                "Use SiFive Freedom E SDK (`freedom-metal`). Configure `metal_spi_config` with `polarity=0`, "
                "`phase=1` (Mode 1), `little_endian=0` (MSB-first), and manual GPIO CS."
            ),
        )
    if m == "Telink_TLSR825x":
        return SdkProfile(
            sdk_slug="telink_sdk",
            sdk_name="Telink BLE SDK (TLSR825x)",
            build_doc="TELINK_SDK_BUILD.md",
            macro_suffix="TELINK_SDK_ADAPTER",
            header_block='#include "drivers.h"',
            ctx_fields="    uint8_t initialized;",
            spi_xfer_body="""    if (tx != NULL && rx != NULL) {
        spi_write_read((unsigned char *)tx, (int)len, rx, (int)len);
    } else if (tx != NULL) {
        spi_write((unsigned char *)tx, (int)len, NULL, 0, (GPIO_PinTypeDef)ctx->cfg.pin_cs);
    } else if (rx != NULL) {
        spi_read(NULL, 0, rx, (int)len, (GPIO_PinTypeDef)ctx->cfg.pin_cs);
    } else {
        return -1;
    }
    return 0;""",
            pin_write_body="    gpio_write((GPIO_PinTypeDef)raw, level ? 1u : 0u);",
            pin_read_body="    return gpio_read((GPIO_PinTypeDef)raw) ? 1 : 0;",
            delay_us_body="    sleep_us(delay_us);",
            init_body="""    spi_master_init(cfg->spi_hz, SPI_MODE1);
    g_ctx.initialized = 1u;""",
            build_notes=(
                "Use the Telink TLSR825x BLE SDK. Configure `spi_master_init(..., SPI_MODE1)` (CPOL=0, CPHA=1) "
                "and decouple BLE advertising/notification transfers from DRDY acquisition."
            ),
        )

    # Generic vendor BSP adapter for remaining 25_Other SoCs/DSPs/RISC-V targets
    return SdkProfile(
        sdk_slug="vendor_bsp",
        sdk_name=f"{m} Vendor BSP / HAL",
        build_doc="VENDOR_BSP_BUILD.md",
        macro_suffix="VENDOR_BSP_ADAPTER",
        header_block=(
            "/* Include your board vendor BSP headers and supply the 4 board-level hooks below. */\n"
            "extern int ads1299_bsp_spi_init(int32_t instance, uint32_t spi_hz);\n"
            "extern int ads1299_bsp_spi_transfer(int32_t instance, const uint8_t *tx, uint8_t *rx, size_t len);\n"
            "extern void ads1299_bsp_gpio_write(int32_t pin_id, int level);\n"
            "extern int ads1299_bsp_gpio_read(int32_t pin_id);\n"
            "extern void ads1299_bsp_delay_us(uint32_t us);"
        ),
        ctx_fields="    int32_t spi_instance;",
        spi_xfer_body="    return ads1299_bsp_spi_transfer(ctx->spi_instance, tx, rx, len);",
        pin_write_body="    ads1299_bsp_gpio_write(raw, level ? 1 : 0);",
        pin_read_body="    return ads1299_bsp_gpio_read(raw) ? 1 : 0;",
        delay_us_body="    ads1299_bsp_delay_us(delay_us);",
        init_body="""    if (ads1299_bsp_spi_init(cfg->spi_instance, cfg->spi_hz) != 0) {
        return -3;
    }
    g_ctx.spi_instance = cfg->spi_instance;""",
        build_notes=(
            f"Integrate with the official vendor BSP / SDK for {m}. "
            "Configure the SPI controller in Mode 1 (CPOL=0, CPHA=1), 8-bit MSB-first, with software-controlled CS."
        ),
    )


# ---------------------------------------------------------------------------
# Code generators
# ---------------------------------------------------------------------------

def render_board_config_h(mcu: str, slug: str, upper: str, prof: SdkProfile) -> str:
    return f"""#ifndef {upper}_BOARD_ADS1299_CONFIG_H
#define {upper}_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the {mcu} port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the {prof.sdk_name} SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified {mcu} binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and {prof.sdk_name} configuration.
 */

typedef int32_t {slug}_board_resource_t;

#define {upper}_BOARD_RESOURCE_UNASSIGNED (({slug}_board_resource_t)-1)

typedef struct {{
    {slug}_board_resource_t spi_instance;
    {slug}_board_resource_t pin_cs;
    {slug}_board_resource_t pin_drdy;
    {slug}_board_resource_t pin_reset;
    {slug}_board_resource_t pin_pwdn;
    {slug}_board_resource_t pin_start;
    uint32_t spi_hz;
}} {slug}_ads1299_board_config_t;

/* Conservative bring-up clock. The {prof.sdk_name} adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define {upper}_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline {slug}_ads1299_board_config_t
{slug}_ads1299_board_config_default(void)
{{
    {slug}_ads1299_board_config_t cfg;
    cfg.spi_instance = {upper}_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = {upper}_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = {upper}_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = {upper}_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = {upper}_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = {upper}_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = {upper}_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}}

static inline int
{slug}_ads1299_board_config_is_complete(
    const {slug}_ads1299_board_config_t *cfg)
{{
    return cfg != 0 &&
           cfg->spi_instance != {upper}_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != {upper}_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != {upper}_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != {upper}_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != {upper}_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != {upper}_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}}

#endif
"""


def render_board_binding_h(mcu: str, slug: str, upper: str, prof: SdkProfile) -> str:
    return f"""#ifndef {upper}_BOARD_ADS1299_BINDING_H
#define {upper}_BOARD_ADS1299_BINDING_H

#include "board_ads1299_config.h"
#include "ads1299_spi.h"

/*
 * Board-to-port binding contract for {mcu}.
 *
 * The strong SDK adapter is supplied by the selected {prof.sdk_name} project
 * so board-specific peripheral identifiers never leak into the shared ADS1299
 * core driver or progressive examples.
 */
typedef enum {{
    {upper}_ADS1299_BIND_OK = 0,
    {upper}_ADS1299_BIND_ERR_ARGUMENT = -1,
    {upper}_ADS1299_BIND_ERR_CONFIG = -2,
    {upper}_ADS1299_BIND_ERR_SDK = -3
}} {slug}_ads1299_bind_result_t;

/*
 * Create a platform HAL from the single board configuration point.
 * The {prof.sdk_name} adapter configures SPI as controller/master, Mode 1
 * (CPOL=0, CPHA=1), 8-bit MSB-first at cfg->spi_hz, and binds the five GPIOs.
 * No ADS1299 register programming belongs in this function.
 */
int {slug}_ads1299_make_hal(
    const {slug}_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal);

#endif
"""


def render_board_binding_c(mcu: str, slug: str, upper: str, prof: SdkProfile) -> str:
    return f"""#include "board_ads1299_binding.h"

#include <stddef.h>

/*
 * Weak SDK seam for the {mcu} board binding.
 *
 * A real {prof.sdk_name} project supplies a strong definition of this
 * function (for example via board/{slug}_{prof.sdk_slug}_adapter.c) and
 * translates cfg resource identifiers to board SPI and GPIO objects.
 *
 * Until a project provides the strong adapter, {slug}_ads1299_make_hal()
 * intentionally fails closed with {upper}_ADS1299_BIND_ERR_SDK.
 */
#if defined(__GNUC__) || defined(__clang__)
__attribute__((weak))
#endif
int {slug}_ads1299_sdk_make_hal(
    const {slug}_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{{
    (void)cfg;
    (void)out_hal;
    return {upper}_ADS1299_BIND_ERR_SDK;
}}

int {slug}_ads1299_make_hal(
    const {slug}_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{{
    int rc;

    if (cfg == NULL || out_hal == NULL) {{
        return {upper}_ADS1299_BIND_ERR_ARGUMENT;
    }}

    if (!{slug}_ads1299_board_config_is_complete(cfg)) {{
        return {upper}_ADS1299_BIND_ERR_CONFIG;
    }}

    /* Fail closed: callers never receive stale callbacks after a failed bind. */
    out_hal->user = NULL;
    out_hal->spi_transfer = NULL;
    out_hal->pin_write = NULL;
    out_hal->pin_read = NULL;
    out_hal->delay_us = NULL;

    rc = {slug}_ads1299_sdk_make_hal(cfg, out_hal);
    if (rc != {upper}_ADS1299_BIND_OK) {{
        out_hal->user = NULL;
        out_hal->spi_transfer = NULL;
        out_hal->pin_write = NULL;
        out_hal->pin_read = NULL;
        out_hal->delay_us = NULL;
        return {upper}_ADS1299_BIND_ERR_SDK;
    }}

    if (out_hal->spi_transfer == NULL || out_hal->pin_write == NULL ||
        out_hal->pin_read == NULL || out_hal->delay_us == NULL) {{
        out_hal->user = NULL;
        out_hal->spi_transfer = NULL;
        out_hal->pin_write = NULL;
        out_hal->pin_read = NULL;
        out_hal->delay_us = NULL;
        return {upper}_ADS1299_BIND_ERR_SDK;
    }}

    return {upper}_ADS1299_BIND_OK;
}}
"""


def render_sdk_adapter_c(mcu: str, slug: str, upper: str, prof: SdkProfile) -> str:
    guard = f"{upper}_ADS1299_ENABLE_{prof.macro_suffix}"
    return f"""/*
 * Optional {prof.sdk_name} adapter for {mcu}.
 *
 * This translation unit is intentionally opt-in. Define {guard}=1 inside
 * a real {prof.sdk_name} project after assigning board resources in
 * board/board_ads1299_config.h. Generic host builds leave it disabled so
 * host tests stay independent of vendor headers.
 *
 * Transport invariants: SPI Master/Controller, Mode 1 (CPOL=0, CPHA=1),
 * 8-bit transfers, MSB-first, software-owned CS. ADS1299 register and frame
 * protocol logic remains exclusively in firmware/core_driver/ads1299.
 */

#include "board_ads1299_binding.h"

#if defined({guard})

#include <stddef.h>
#include <stdint.h>

{prof.header_block}

typedef struct {{
{prof.ctx_fields}
    {slug}_ads1299_board_config_t cfg;
}} {slug}_ads1299_sdk_context_t;

static {slug}_ads1299_sdk_context_t g_ctx;

static int resolve_board_pin(const {slug}_ads1299_board_config_t *cfg,
                             ads1299_platform_pin_t pin,
                             {slug}_board_resource_t *out_raw)
{{
    {slug}_board_resource_t raw = {upper}_BOARD_RESOURCE_UNASSIGNED;

    if (cfg == NULL || out_raw == NULL) {{
        return -1;
    }}
    switch (pin) {{
        case ADS1299_PIN_CS:    raw = cfg->pin_cs;    break;
        case ADS1299_PIN_RESET: raw = cfg->pin_reset; break;
        case ADS1299_PIN_PWDN:  raw = cfg->pin_pwdn;  break;
        case ADS1299_PIN_START: raw = cfg->pin_start; break;
        case ADS1299_PIN_DRDY:  raw = cfg->pin_drdy;  break;
        default:                return -1;
    }}
    if (raw == {upper}_BOARD_RESOURCE_UNASSIGNED) {{
        return -1;
    }}
    *out_raw = raw;
    return 0;
}}

static int sdk_spi_transfer(void *user,
                            const uint8_t *tx,
                            uint8_t *rx,
                            size_t len)
{{
    {slug}_ads1299_sdk_context_t *ctx = ({slug}_ads1299_sdk_context_t *)user;
    if (ctx == NULL || len == 0u || (tx == NULL && rx == NULL)) {{
        return -1;
    }}
{prof.spi_xfer_body}
}}

static void sdk_pin_write(void *user, ads1299_platform_pin_t pin, int level)
{{
    {slug}_ads1299_sdk_context_t *ctx = ({slug}_ads1299_sdk_context_t *)user;
    {slug}_board_resource_t raw = {upper}_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {{
        return;
    }}
{prof.pin_write_body}
}}

static int sdk_pin_read(void *user, ads1299_platform_pin_t pin)
{{
    {slug}_ads1299_sdk_context_t *ctx = ({slug}_ads1299_sdk_context_t *)user;
    {slug}_board_resource_t raw = {upper}_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {{
        return 1;
    }}
{prof.pin_read_body}
}}

static void sdk_delay_us(void *user, uint32_t delay_us)
{{
    (void)user;
{prof.delay_us_body}
}}

int {slug}_ads1299_sdk_make_hal(
    const {slug}_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{{
    if (cfg == NULL || out_hal == NULL ||
        !{slug}_ads1299_board_config_is_complete(cfg)) {{
        return {upper}_ADS1299_BIND_ERR_CONFIG;
    }}

    g_ctx.cfg = *cfg;
{prof.init_body}

    /* Safe inactive defaults before shared core reset/probe sequence begins. */
    sdk_pin_write(&g_ctx, ADS1299_PIN_CS, 1);
    sdk_pin_write(&g_ctx, ADS1299_PIN_START, 0);
    sdk_pin_write(&g_ctx, ADS1299_PIN_RESET, 1);
    sdk_pin_write(&g_ctx, ADS1299_PIN_PWDN, 1);

    out_hal->user = &g_ctx;
    out_hal->spi_transfer = sdk_spi_transfer;
    out_hal->pin_write = sdk_pin_write;
    out_hal->pin_read = sdk_pin_read;
    out_hal->delay_us = sdk_delay_us;
    return {upper}_ADS1299_BIND_OK;
}}

#endif /* {guard} */
"""


def render_probe_id_c(mcu: str, slug: str, upper: str) -> str:
    return f"""/* {mcu} progressive example 1: initialize board binding and validate ADS1299 ID.
 * Hardware-dependent SPI/GPIO assignments stay in board_ads1299_config.h. */
#include "ads1299.h"
#include "ads1299_spi.h"
#include "board_ads1299_binding.h"

int main(void)
{{
    ads1299_platform_hal_t hal;
    ads1299_mcu_port_t mcu;
    ads1299_t device;
    ads1299_device_id_t identity;
    {slug}_ads1299_board_config_t cfg = {slug}_ads1299_board_config_default();

    if ({slug}_ads1299_make_hal(&cfg, &hal) != {upper}_ADS1299_BIND_OK) return 1;
    if (ads1299_mcu_port_init(&mcu, &hal) != 0) return 2;

    ads1299_port_t port = ads1299_mcu_make_port(&mcu);
    if (ads1299_init(&device, &port) != ADS1299_OK) return 3;
    if (ads1299_hardware_reset(&device) != ADS1299_OK) return 4;
    if (ads1299_sdatac(&device) != ADS1299_OK) return 5;
    if (ads1299_read_device_id(&device, &identity) != ADS1299_OK) return 6;
    if (!identity.is_ads1299_family) return 7;

    /* Attach a debugger here: identity now holds decoded device ID and channel_count. */
    return 0;
}}
"""


def render_internal_test_c(mcu: str, slug: str, upper: str) -> str:
    return f"""/* {mcu} progressive example 2: ADS1299 internal test signal diagnostic.
 * Board/SDK details stay behind board_ads1299_binding and ads1299_port. */
#include "ads1299.h"
#include "ads1299_spi.h"
#include "board_ads1299_binding.h"

int main(void)
{{
    ads1299_platform_hal_t hal;
    ads1299_mcu_port_t mcu;
    ads1299_t device;
    ads1299_device_id_t identity;
    ads1299_frame_t frame;
    {slug}_ads1299_board_config_t cfg = {slug}_ads1299_board_config_default();

    if ({slug}_ads1299_make_hal(&cfg, &hal) != {upper}_ADS1299_BIND_OK) return 1;
    if (ads1299_mcu_port_init(&mcu, &hal) != 0) return 2;

    ads1299_port_t port = ads1299_mcu_make_port(&mcu);
    if (ads1299_init(&device, &port) != ADS1299_OK) return 3;
    if (ads1299_hardware_reset(&device) != ADS1299_OK) return 4;
    if (ads1299_sdatac(&device) != ADS1299_OK) return 5;
    if (ads1299_read_device_id(&device, &identity) != ADS1299_OK ||
        !identity.is_ads1299_family) return 6;

    if (ads1299_configure_internal_test(&device, ADS1299_GAIN_24, 0,
                                        ADS1299_TEST_FREQ_FCLK_DIV_2_21) != ADS1299_OK)
        return 7;
    if (ads1299_rdatac(&device) != ADS1299_OK) return 8;
    if (ads1299_start(&device) != ADS1299_OK) {{
        (void)ads1299_sdatac(&device);
        return 9;
    }}

    for (unsigned sample = 0; sample < 32u; ++sample) {{
        if (ads1299_wait_drdy(&device, 100000u, 100u) != ADS1299_OK) {{
            (void)ads1299_stop(&device);
            (void)ads1299_sdatac(&device);
            return 10;
        }}
        if (ads1299_read_frame_continuous(&device, &frame) != ADS1299_OK) {{
            (void)ads1299_stop(&device);
            (void)ads1299_sdatac(&device);
            return 11;
        }}
    }}

    if (ads1299_stop(&device) != ADS1299_OK) return 12;
    if (ads1299_sdatac(&device) != ADS1299_OK) return 13;
    return 0;
}}
"""


def render_input_short_c(mcu: str, slug: str, upper: str) -> str:
    return f"""/* {mcu} progressive example 3: ADS1299 input-short noise-floor diagnostic.
 * Board/SDK details stay behind board_ads1299_binding and ads1299_port. */
#include "ads1299.h"
#include "ads1299_spi.h"
#include "board_ads1299_binding.h"

int main(void)
{{
    ads1299_platform_hal_t hal;
    ads1299_mcu_port_t mcu;
    ads1299_t device;
    ads1299_device_id_t identity;
    ads1299_frame_t frame;
    {slug}_ads1299_board_config_t cfg = {slug}_ads1299_board_config_default();

    if ({slug}_ads1299_make_hal(&cfg, &hal) != {upper}_ADS1299_BIND_OK) return 1;
    if (ads1299_mcu_port_init(&mcu, &hal) != 0) return 2;

    ads1299_port_t port = ads1299_mcu_make_port(&mcu);
    if (ads1299_init(&device, &port) != ADS1299_OK) return 3;
    if (ads1299_hardware_reset(&device) != ADS1299_OK) return 4;
    if (ads1299_sdatac(&device) != ADS1299_OK) return 5;
    if (ads1299_read_device_id(&device, &identity) != ADS1299_OK ||
        !identity.is_ads1299_family) return 6;

    if (ads1299_configure_input_short_test(&device, ADS1299_GAIN_24) != ADS1299_OK)
        return 7;
    if (ads1299_rdatac(&device) != ADS1299_OK) return 8;
    if (ads1299_start(&device) != ADS1299_OK) {{
        (void)ads1299_sdatac(&device);
        return 9;
    }}

    for (unsigned sample = 0; sample < 32u; ++sample) {{
        if (ads1299_wait_drdy(&device, 100000u, 100u) != ADS1299_OK) {{
            (void)ads1299_stop(&device);
            (void)ads1299_sdatac(&device);
            return 10;
        }}
        if (ads1299_read_frame_continuous(&device, &frame) != ADS1299_OK) {{
            (void)ads1299_stop(&device);
            (void)ads1299_sdatac(&device);
            return 11;
        }}
    }}

    if (ads1299_stop(&device) != ADS1299_OK) return 12;
    if (ads1299_sdatac(&device) != ADS1299_OK) return 13;
    return 0;
}}
"""


def render_eeg_250sps_c(mcu: str, slug: str, upper: str) -> str:
    return f"""/* {mcu} progressive example 4: bounded 250-SPS normal-input EEG acquisition.
 * Uses shared-core helpers rather than duplicating ADS1299 register literals. */
#include "ads1299.h"
#include "ads1299_spi.h"
#include "board_ads1299_binding.h"

static int clean_stop(ads1299_t *device)
{{
    int rc = 0;
    if (ads1299_stop(device) != ADS1299_OK) rc = 1;
    if (ads1299_sdatac(device) != ADS1299_OK) rc = 1;
    return rc;
}}

int main(void)
{{
    ads1299_platform_hal_t hal;
    ads1299_mcu_port_t mcu;
    ads1299_t device;
    ads1299_device_id_t identity;
    ads1299_frame_t frame;
    {slug}_ads1299_board_config_t cfg = {slug}_ads1299_board_config_default();

    if ({slug}_ads1299_make_hal(&cfg, &hal) != {upper}_ADS1299_BIND_OK) return 1;
    if (ads1299_mcu_port_init(&mcu, &hal) != 0) return 2;

    ads1299_port_t port = ads1299_mcu_make_port(&mcu);
    if (ads1299_init(&device, &port) != ADS1299_OK) return 3;
    if (ads1299_hardware_reset(&device) != ADS1299_OK) return 4;
    if (ads1299_sdatac(&device) != ADS1299_OK) return 5;
    if (ads1299_read_device_id(&device, &identity) != ADS1299_OK ||
        !identity.is_ads1299_family) return 6;

    if (ads1299_set_data_rate(&device, ADS1299_DR_250SPS) != ADS1299_OK)
        return 7;

    for (uint8_t ch = 1u; ch <= identity.channel_count; ++ch) {{
        if (ads1299_set_channel(&device, ch, ADS1299_GAIN_24,
                                ADS1299_MUX_NORMAL, 0, 0) != ADS1299_OK)
            return 8;
    }}

    if (ads1299_rdatac(&device) != ADS1299_OK) return 9;
    if (ads1299_start(&device) != ADS1299_OK) {{
        (void)ads1299_sdatac(&device);
        return 10;
    }}

    for (unsigned sample = 0; sample < 250u; ++sample) {{
        if (ads1299_wait_drdy(&device, 100000u, 100u) != ADS1299_OK) {{
            (void)clean_stop(&device);
            return 11;
        }}
        if (ads1299_read_frame_continuous(&device, &frame) != ADS1299_OK) {{
            (void)clean_stop(&device);
            return 12;
        }}
    }}

    if (clean_stop(&device) != 0) return 13;
    return 0;
}}
"""


def render_stream_bounded_c(mcu: str, slug: str, upper: str) -> str:
    return f"""/* {mcu} progressive example 5: bounded nonblocking streaming pattern.
 *
 * Acquisition and transport are strictly decoupled: DRDY capture enqueues into
 * a fixed-depth ring buffer; transport dequeues independently without blocking
 * 250-SPS sampling. Overflows are explicit via queue.dropped.
 */
#include <stddef.h>
#include <stdint.h>

#include "ads1299.h"
#include "ads1299_spi.h"
#include "board_ads1299_binding.h"

#define STREAM_QUEUE_DEPTH 16u
#define STREAM_CAPTURE_FRAMES 250u

typedef struct {{
    ads1299_frame_t slots[STREAM_QUEUE_DEPTH];
    volatile uint8_t head;
    volatile uint8_t tail;
    volatile uint8_t count;
    volatile uint32_t dropped;
}} frame_queue_t;

static int queue_push(frame_queue_t *q, const ads1299_frame_t *frame)
{{
    if (!q || !frame) return -1;
    if (q->count >= STREAM_QUEUE_DEPTH) {{
        q->dropped++;
        return 1;
    }}
    q->slots[q->head] = *frame;
    q->head = (uint8_t)((q->head + 1u) % STREAM_QUEUE_DEPTH);
    q->count++;
    return 0;
}}

static int queue_pop(frame_queue_t *q, ads1299_frame_t *frame)
{{
    if (!q || !frame) return -1;
    if (q->count == 0u) return 1;
    *frame = q->slots[q->tail];
    q->tail = (uint8_t)((q->tail + 1u) % STREAM_QUEUE_DEPTH);
    q->count--;
    return 0;
}}

static int clean_stop(ads1299_t *device)
{{
    int rc = 0;
    if (ads1299_stop(device) != ADS1299_OK) rc = 1;
    if (ads1299_sdatac(device) != ADS1299_OK) rc = 1;
    return rc;
}}

static int transport_try_send(const ads1299_frame_t *frame)
{{
    (void)frame;
    return 0;
}}

int main(void)
{{
    ads1299_platform_hal_t hal;
    ads1299_mcu_port_t mcu;
    ads1299_t device;
    ads1299_device_id_t identity;
    ads1299_frame_t frame;
    frame_queue_t queue = {{0}};
    {slug}_ads1299_board_config_t cfg = {slug}_ads1299_board_config_default();

    if ({slug}_ads1299_make_hal(&cfg, &hal) != {upper}_ADS1299_BIND_OK) return 1;
    if (ads1299_mcu_port_init(&mcu, &hal) != 0) return 2;

    ads1299_port_t port = ads1299_mcu_make_port(&mcu);
    if (ads1299_init(&device, &port) != ADS1299_OK) return 3;
    if (ads1299_hardware_reset(&device) != ADS1299_OK) return 4;
    if (ads1299_sdatac(&device) != ADS1299_OK) return 5;
    if (ads1299_read_device_id(&device, &identity) != ADS1299_OK ||
        !identity.is_ads1299_family) return 6;
    if (ads1299_set_data_rate(&device, ADS1299_DR_250SPS) != ADS1299_OK) return 7;

    for (uint8_t ch = 1u; ch <= identity.channel_count; ++ch) {{
        if (ads1299_set_channel(&device, ch, ADS1299_GAIN_24,
                                ADS1299_MUX_NORMAL, 0, 0) != ADS1299_OK)
            return 8;
    }}

    if (ads1299_rdatac(&device) != ADS1299_OK) return 9;
    if (ads1299_start(&device) != ADS1299_OK) {{
        (void)ads1299_sdatac(&device);
        return 10;
    }}

    for (unsigned n = 0; n < STREAM_CAPTURE_FRAMES; ++n) {{
        if (ads1299_wait_drdy(&device, 100000u, 100u) != ADS1299_OK) {{
            (void)clean_stop(&device);
            return 11;
        }}
        if (ads1299_read_frame_continuous(&device, &frame) != ADS1299_OK) {{
            (void)clean_stop(&device);
            return 12;
        }}
        (void)queue_push(&queue, &frame);
        if (queue_pop(&queue, &frame) == 0) {{
            (void)transport_try_send(&frame);
        }}
    }}

    if (clean_stop(&device) != 0) return 13;
    return (queue.dropped == 0u) ? 0 : 14;
}}
"""


def render_test_port_validation_c() -> str:
    return """#include <assert.h>
#include <stddef.h>
#include <stdint.h>

#include "ads1299_spi.h"

static int fake_spi(void *user, const uint8_t *tx, uint8_t *rx, size_t len)
{
    (void)user;
    (void)tx;
    (void)rx;
    return len > 0u ? 0 : -1;
}

static void fake_write(void *user, ads1299_platform_pin_t pin, int level)
{
    (void)user;
    (void)pin;
    (void)level;
}

static int fake_read(void *user, ads1299_platform_pin_t pin)
{
    (void)user;
    (void)pin;
    return 1;
}

static void fake_delay(void *user, uint32_t us)
{
    (void)user;
    (void)us;
}

int main(void)
{
    ads1299_mcu_port_t ctx;
    ads1299_platform_hal_t hal = {
        .user = NULL,
        .spi_transfer = fake_spi,
        .pin_write = fake_write,
        .pin_read = fake_read,
        .delay_us = fake_delay,
    };

    assert(ads1299_mcu_port_init(NULL, &hal) == -1);
    assert(ads1299_mcu_port_init(&ctx, NULL) == -1);

    ads1299_platform_hal_t invalid = hal;
    invalid.spi_transfer = NULL;
    assert(ads1299_mcu_port_init(&ctx, &invalid) == -1);
    invalid = hal;
    invalid.pin_write = NULL;
    assert(ads1299_mcu_port_init(&ctx, &invalid) == -1);
    invalid = hal;
    invalid.pin_read = NULL;
    assert(ads1299_mcu_port_init(&ctx, &invalid) == -1);
    invalid = hal;
    invalid.delay_us = NULL;
    assert(ads1299_mcu_port_init(&ctx, &invalid) == -1);

    assert(ads1299_mcu_port_init(&ctx, &hal) == 0);

    ads1299_port_t port = ads1299_mcu_make_port(&ctx);
    assert(port.user == &ctx);
    assert(port.spi_transfer != NULL);
    assert(port.cs_write != NULL);
    assert(port.reset_write != NULL);
    assert(port.pwdn_write != NULL);
    assert(port.start_write != NULL);
    assert(port.drdy_read != NULL);
    assert(port.delay_us != NULL);

    uint8_t byte = 0u;
    assert(ads1299_mcu_spi_transfer(NULL, &byte, NULL, 1u) == -1);
    assert(ads1299_mcu_spi_transfer(&ctx, NULL, NULL, 1u) == -1);
    assert(ads1299_mcu_spi_transfer(&ctx, &byte, NULL, 0u) == -1);
    assert(ads1299_mcu_spi_write(&ctx, NULL, 1u) == -1);
    assert(ads1299_mcu_spi_read(&ctx, NULL, 1u) == -1);
    assert(ads1299_mcu_spi_write(&ctx, &byte, 1u) == 0);
    assert(ads1299_mcu_spi_read(&ctx, &byte, 1u) == 0);

    return 0;
}
"""


def render_test_board_config_c(slug: str, upper: str) -> str:
    return f"""#include <assert.h>

#include "../board/board_ads1299_config.h"

int main(void)
{{
    {slug}_ads1299_board_config_t cfg =
        {slug}_ads1299_board_config_default();

    assert(cfg.spi_hz == {upper}_ADS1299_DEFAULT_SPI_HZ);
    assert(!{slug}_ads1299_board_config_is_complete(&cfg));

    cfg.spi_instance = 0;
    cfg.pin_cs = 1;
    cfg.pin_drdy = 2;
    cfg.pin_reset = 3;
    cfg.pin_pwdn = 4;
    cfg.pin_start = 5;
    assert({slug}_ads1299_board_config_is_complete(&cfg));

    cfg.spi_hz = 0u;
    assert(!{slug}_ads1299_board_config_is_complete(&cfg));

    cfg.spi_hz = 4000001u;
    assert(!{slug}_ads1299_board_config_is_complete(&cfg));

    cfg.spi_hz = 4000000u;
    assert({slug}_ads1299_board_config_is_complete(&cfg));

    return 0;
}}
"""


def render_test_board_binding_c(slug: str, upper: str) -> str:
    return f"""#include <assert.h>
#include <stddef.h>
#include <stdint.h>

#include "board_ads1299_binding.h"

static int g_sdk_result = {upper}_ADS1299_BIND_OK;
static int g_emit_complete_hal = 1;

static int fake_spi(void *user, const uint8_t *tx, uint8_t *rx, size_t len)
{{
    (void)user;
    (void)tx;
    (void)rx;
    (void)len;
    return 0;
}}

static void fake_write(void *user, ads1299_platform_pin_t pin, int level)
{{
    (void)user;
    (void)pin;
    (void)level;
}}

static int fake_read(void *user, ads1299_platform_pin_t pin)
{{
    (void)user;
    (void)pin;
    return 0;
}}

static void fake_delay(void *user, uint32_t us)
{{
    (void)user;
    (void)us;
}}

/* Strong test definition overrides the weak repository SDK seam. */
int {slug}_ads1299_sdk_make_hal(
    const {slug}_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{{
    (void)cfg;
    if (g_sdk_result != {upper}_ADS1299_BIND_OK) {{
        return g_sdk_result;
    }}
    out_hal->user = (void *)(uintptr_t)0x1234u;
    out_hal->spi_transfer = fake_spi;
    out_hal->pin_write = fake_write;
    out_hal->pin_read = fake_read;
    out_hal->delay_us = g_emit_complete_hal ? fake_delay : NULL;
    return {upper}_ADS1299_BIND_OK;
}}

static {slug}_ads1299_board_config_t complete_config(void)
{{
    {slug}_ads1299_board_config_t cfg =
        {slug}_ads1299_board_config_default();
    cfg.spi_instance = 0;
    cfg.pin_cs = 1;
    cfg.pin_drdy = 2;
    cfg.pin_reset = 3;
    cfg.pin_pwdn = 4;
    cfg.pin_start = 5;
    return cfg;
}}

static void assert_hal_cleared(const ads1299_platform_hal_t *hal)
{{
    assert(hal->user == NULL);
    assert(hal->spi_transfer == NULL);
    assert(hal->pin_write == NULL);
    assert(hal->pin_read == NULL);
    assert(hal->delay_us == NULL);
}}

int main(void)
{{
    {slug}_ads1299_board_config_t cfg = complete_config();
    ads1299_platform_hal_t hal = {{0}};

    assert({slug}_ads1299_make_hal(NULL, &hal) ==
           {upper}_ADS1299_BIND_ERR_ARGUMENT);
    assert({slug}_ads1299_make_hal(&cfg, NULL) ==
           {upper}_ADS1299_BIND_ERR_ARGUMENT);

    cfg.pin_cs = {upper}_BOARD_RESOURCE_UNASSIGNED;
    assert({slug}_ads1299_make_hal(&cfg, &hal) ==
           {upper}_ADS1299_BIND_ERR_CONFIG);

    cfg = complete_config();
    g_sdk_result = -99;
    hal.user = (void *)(uintptr_t)1u;
    hal.spi_transfer = fake_spi;
    assert({slug}_ads1299_make_hal(&cfg, &hal) ==
           {upper}_ADS1299_BIND_ERR_SDK);
    assert_hal_cleared(&hal);

    g_sdk_result = {upper}_ADS1299_BIND_OK;
    g_emit_complete_hal = 0;
    assert({slug}_ads1299_make_hal(&cfg, &hal) ==
           {upper}_ADS1299_BIND_ERR_SDK);
    assert_hal_cleared(&hal);

    g_emit_complete_hal = 1;
    assert({slug}_ads1299_make_hal(&cfg, &hal) ==
           {upper}_ADS1299_BIND_OK);
    assert(hal.user != NULL);
    assert(hal.spi_transfer == fake_spi);
    assert(hal.pin_write == fake_write);
    assert(hal.pin_read == fake_read);
    assert(hal.delay_us == fake_delay);

    return 0;
}}
"""


def render_build_md(mcu: str, slug: str, upper: str, prof: SdkProfile) -> str:
    guard = f"{upper}_ADS1299_ENABLE_{prof.macro_suffix}"
    adapter_file = f"board/{slug}_{prof.sdk_slug}_adapter.c"
    return f"""# {mcu} {prof.sdk_name} Build Integration

Status: TEMPLATE / PLANNED (host contract tests pass; target cross-compiler and board verification require the vendor SDK and physical hardware).

{prof.build_notes}

## Source files to add to your {prof.sdk_name} project

- Shared core driver: `firmware/core_driver/ads1299/` (`ads1299.c`, `ads1299_frame.c`, `ads1299_model.c`, `ads1299_multi.c`)
- MCU port layer: `ads1299_port/ads1299_spi.c`, `ads1299_port/ads1299_gpio.c`, `ads1299_port/ads1299_drdy.c`
- Board binding and adapter: `board/board_ads1299_binding.c`, `{adapter_file}`
- Exactly one progressive bring-up example at a time:
  1. `examples/probe_id.c`
  2. `examples/internal_test.c`
  3. `examples/input_short.c`
  4. `examples/eeg_250sps.c`
  5. `examples/stream_bounded.c`

## Include paths and opt-in macro

- Add include directories: `firmware/core_driver/ads1299`, `ads1299_port`, `board`, and your {prof.sdk_name} device/board headers.
- Define `{guard}=1` when compiling `{adapter_file}`. Without this macro, `board/board_ads1299_binding.c` intentionally fails closed with `{upper}_ADS1299_BIND_ERR_SDK`.

## Hardware contract and bring-up order

- SPI bus: Master/Controller, Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first, software-controlled CS. Start at 1 MHz; the default validator caps bring-up at 4 MHz.
- GPIOs: `DRDY` input (active-low), `CS`, `RESET`, `PWDN`, `START` outputs. Assign concrete board resource IDs in `board/board_ads1299_config.h`.
- Keep all ADS1299 register and acquisition semantics in `firmware/core_driver/ads1299`. Keep radio/network/console transport outside the DRDY-critical path.
- Keep status as `Planned` until an actual {prof.sdk_name} toolchain build succeeds (`Compiles`) and physical bench capture succeeds (`Bench-tested`).
"""


def write_if_missing(path: Path, content: str, force: bool) -> bool:
    if path.exists() and not force:
        return False
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(content, encoding="utf-8")
    return True


def is_scaffold_only(mcu_dir: Path) -> bool:
    has_board_cfg = (mcu_dir / "board" / "board_ads1299_config.h").is_file()
    has_board_bind = (mcu_dir / "board" / "board_ads1299_binding.c").is_file()
    has_probe = (mcu_dir / "examples" / "probe_id.c").is_file()
    has_adapter = any(
        "adapter" in str(p.relative_to(mcu_dir)) or p.name.endswith("_adapter.c")
        or p.name == "board_sdk.c" or p.name.endswith("_hal.c")
        for p in mcu_dir.rglob("*.c")
    )
    file_count = sum(1 for p in mcu_dir.rglob("*") if p.is_file())
    return not (has_board_cfg and has_board_bind and has_probe) and not (has_adapter or file_count > 20)


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--force", action="store_true", help="Overwrite generated files on target MCUs")
    args = ap.parse_args()

    upgraded = 0
    files_written = 0

    for vendor_dir in sorted(MCU_ROOT.iterdir()):
        if not vendor_dir.is_dir() or vendor_dir.name.startswith("_"):
            continue
        for mcu_dir in sorted(vendor_dir.iterdir()):
            if not mcu_dir.is_dir():
                continue
            if not args.force and not is_scaffold_only(mcu_dir):
                continue

            mcu_name = mcu_dir.name
            slug = _c_slug(mcu_name)
            upper = slug.upper()
            prof = get_sdk_profile(vendor_dir.name, mcu_name)

            targets = {
                mcu_dir / "board" / "board_ads1299_config.h": render_board_config_h(mcu_name, slug, upper, prof),
                mcu_dir / "board" / "board_ads1299_binding.h": render_board_binding_h(mcu_name, slug, upper, prof),
                mcu_dir / "board" / "board_ads1299_binding.c": render_board_binding_c(mcu_name, slug, upper, prof),
                mcu_dir / "board" / f"{slug}_{prof.sdk_slug}_adapter.c": render_sdk_adapter_c(mcu_name, slug, upper, prof),
                mcu_dir / "examples" / "probe_id.c": render_probe_id_c(mcu_name, slug, upper),
                mcu_dir / "examples" / "internal_test.c": render_internal_test_c(mcu_name, slug, upper),
                mcu_dir / "examples" / "input_short.c": render_input_short_c(mcu_name, slug, upper),
                mcu_dir / "examples" / "eeg_250sps.c": render_eeg_250sps_c(mcu_name, slug, upper),
                mcu_dir / "examples" / "stream_bounded.c": render_stream_bounded_c(mcu_name, slug, upper),
                mcu_dir / "tests" / "test_port_validation.c": render_test_port_validation_c(),
                mcu_dir / "tests" / "test_board_config.c": render_test_board_config_c(slug, upper),
                mcu_dir / "tests" / "test_board_binding.c": render_test_board_binding_c(slug, upper),
                mcu_dir / prof.build_doc: render_build_md(mcu_name, slug, upper, prof),
            }

            wrote_any = False
            for path, content in targets.items():
                if write_if_missing(path, content, args.force):
                    files_written += 1
                    wrote_any = True
            if wrote_any:
                upgraded += 1

    print(f"Upgraded {upgraded} scaffold-only MCU targets ({files_written} files written).")


if __name__ == "__main__":
    main()
