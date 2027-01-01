#ifndef STC32G12K128_BOARD_ADS1299_BINDING_H
#define STC32G12K128_BOARD_ADS1299_BINDING_H

#include "board_ads1299_config.h"
#include "ads1299_spi.h"

/*
 * Board-to-port binding contract for STC32G12K128.
 *
 * The strong SDK adapter is supplied by the selected STC32G Keil C251 / STC Library project
 * so board-specific peripheral identifiers never leak into the shared ADS1299
 * core driver or progressive examples.
 */
typedef enum {
    STC32G12K128_ADS1299_BIND_OK = 0,
    STC32G12K128_ADS1299_BIND_ERR_ARGUMENT = -1,
    STC32G12K128_ADS1299_BIND_ERR_CONFIG = -2,
    STC32G12K128_ADS1299_BIND_ERR_SDK = -3
} stc32g12k128_ads1299_bind_result_t;

/*
 * Create a platform HAL from the single board configuration point.
 * The STC32G Keil C251 / STC Library adapter configures SPI as controller/master, Mode 1
 * (CPOL=0, CPHA=1), 8-bit MSB-first at cfg->spi_hz, and binds the five GPIOs.
 * No ADS1299 register programming belongs in this function.
 */
int stc32g12k128_ads1299_make_hal(
    const stc32g12k128_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal);

#endif
