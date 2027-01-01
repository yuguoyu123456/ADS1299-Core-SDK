#ifndef TM4C123GH6PM_BOARD_ADS1299_BINDING_H
#define TM4C123GH6PM_BOARD_ADS1299_BINDING_H

#include "board_ads1299_config.h"
#include "ads1299_spi.h"

/*
 * Board-to-port binding contract for TM4C123GH6PM.
 *
 * The strong SDK adapter is supplied by the selected TI TivaWare Peripheral Driver Library project
 * so board-specific peripheral identifiers never leak into the shared ADS1299
 * core driver or progressive examples.
 */
typedef enum {
    TM4C123GH6PM_ADS1299_BIND_OK = 0,
    TM4C123GH6PM_ADS1299_BIND_ERR_ARGUMENT = -1,
    TM4C123GH6PM_ADS1299_BIND_ERR_CONFIG = -2,
    TM4C123GH6PM_ADS1299_BIND_ERR_SDK = -3
} tm4c123gh6pm_ads1299_bind_result_t;

/*
 * Create a platform HAL from the single board configuration point.
 * The TI TivaWare Peripheral Driver Library adapter configures SPI as controller/master, Mode 1
 * (CPOL=0, CPHA=1), 8-bit MSB-first at cfg->spi_hz, and binds the five GPIOs.
 * No ADS1299 register programming belongs in this function.
 */
int tm4c123gh6pm_ads1299_make_hal(
    const tm4c123gh6pm_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal);

#endif
