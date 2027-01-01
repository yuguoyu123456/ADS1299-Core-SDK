#ifndef PIC32CM_LS_BOARD_ADS1299_BINDING_H
#define PIC32CM_LS_BOARD_ADS1299_BINDING_H

#include "board_ads1299_config.h"
#include "ads1299_spi.h"

/*
 * Board-to-port binding contract for PIC32CM_LS.
 *
 * The strong SDK adapter is supplied by the selected Microchip MPLAB Harmony v3 project
 * so board-specific peripheral identifiers never leak into the shared ADS1299
 * core driver or progressive examples.
 */
typedef enum {
    PIC32CM_LS_ADS1299_BIND_OK = 0,
    PIC32CM_LS_ADS1299_BIND_ERR_ARGUMENT = -1,
    PIC32CM_LS_ADS1299_BIND_ERR_CONFIG = -2,
    PIC32CM_LS_ADS1299_BIND_ERR_SDK = -3
} pic32cm_ls_ads1299_bind_result_t;

/*
 * Create a platform HAL from the single board configuration point.
 * The Microchip MPLAB Harmony v3 adapter configures SPI as controller/master, Mode 1
 * (CPOL=0, CPHA=1), 8-bit MSB-first at cfg->spi_hz, and binds the five GPIOs.
 * No ADS1299 register programming belongs in this function.
 */
int pic32cm_ls_ads1299_make_hal(
    const pic32cm_ls_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal);

#endif
