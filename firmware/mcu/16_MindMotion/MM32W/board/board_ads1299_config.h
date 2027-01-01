#ifndef MM32W_BOARD_ADS1299_CONFIG_H
#define MM32W_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the MM32W port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the MindMotion MM32 SDK SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified MM32W binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and MindMotion MM32 SDK configuration.
 */

typedef int32_t mm32w_board_resource_t;

#define MM32W_BOARD_RESOURCE_UNASSIGNED ((mm32w_board_resource_t)-1)

typedef struct {
    mm32w_board_resource_t spi_instance;
    mm32w_board_resource_t pin_cs;
    mm32w_board_resource_t pin_drdy;
    mm32w_board_resource_t pin_reset;
    mm32w_board_resource_t pin_pwdn;
    mm32w_board_resource_t pin_start;
    uint32_t spi_hz;
} mm32w_ads1299_board_config_t;

/* Conservative bring-up clock. The MindMotion MM32 SDK adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define MM32W_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline mm32w_ads1299_board_config_t
mm32w_ads1299_board_config_default(void)
{
    mm32w_ads1299_board_config_t cfg;
    cfg.spi_instance = MM32W_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = MM32W_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = MM32W_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = MM32W_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = MM32W_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = MM32W_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = MM32W_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
mm32w_ads1299_board_config_is_complete(
    const mm32w_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != MM32W_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != MM32W_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != MM32W_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != MM32W_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != MM32W_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != MM32W_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
