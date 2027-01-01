#ifndef XIAOMI_PINE_RISCV_BOARD_ADS1299_BINDING_H
#define XIAOMI_PINE_RISCV_BOARD_ADS1299_BINDING_H

#include "board_ads1299_config.h"
#include "ads1299_spi.h"

/*
 * Board-to-port binding contract for Xiaomi_Pine_RISCV.
 *
 * The strong SDK adapter is supplied by the selected Xiaomi_Pine_RISCV Vendor BSP / HAL project
 * so board-specific peripheral identifiers never leak into the shared ADS1299
 * core driver or progressive examples.
 */
typedef enum {
    XIAOMI_PINE_RISCV_ADS1299_BIND_OK = 0,
    XIAOMI_PINE_RISCV_ADS1299_BIND_ERR_ARGUMENT = -1,
    XIAOMI_PINE_RISCV_ADS1299_BIND_ERR_CONFIG = -2,
    XIAOMI_PINE_RISCV_ADS1299_BIND_ERR_SDK = -3
} xiaomi_pine_riscv_ads1299_bind_result_t;

/*
 * Create a platform HAL from the single board configuration point.
 * The Xiaomi_Pine_RISCV Vendor BSP / HAL adapter configures SPI as controller/master, Mode 1
 * (CPOL=0, CPHA=1), 8-bit MSB-first at cfg->spi_hz, and binds the five GPIOs.
 * No ADS1299 register programming belongs in this function.
 */
int xiaomi_pine_riscv_ads1299_make_hal(
    const xiaomi_pine_riscv_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal);

#endif
