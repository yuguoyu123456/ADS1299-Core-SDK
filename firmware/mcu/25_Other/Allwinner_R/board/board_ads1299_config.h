#ifndef ALLWINNER_R_BOARD_ADS1299_CONFIG_H
#define ALLWINNER_R_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the Allwinner_R port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Allwinner_R Vendor BSP / HAL SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified Allwinner_R binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Allwinner_R Vendor BSP / HAL configuration.
 */

typedef int32_t allwinner_r_board_resource_t;

#define ALLWINNER_R_BOARD_RESOURCE_UNASSIGNED ((allwinner_r_board_resource_t)-1)

typedef struct {
    allwinner_r_board_resource_t spi_instance;
    allwinner_r_board_resource_t pin_cs;
    allwinner_r_board_resource_t pin_drdy;
    allwinner_r_board_resource_t pin_reset;
    allwinner_r_board_resource_t pin_pwdn;
    allwinner_r_board_resource_t pin_start;
    uint32_t spi_hz;
} allwinner_r_ads1299_board_config_t;

/* Conservative bring-up clock. The Allwinner_R Vendor BSP / HAL adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define ALLWINNER_R_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline allwinner_r_ads1299_board_config_t
allwinner_r_ads1299_board_config_default(void)
{
    allwinner_r_ads1299_board_config_t cfg;
    cfg.spi_instance = ALLWINNER_R_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = ALLWINNER_R_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = ALLWINNER_R_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = ALLWINNER_R_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = ALLWINNER_R_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = ALLWINNER_R_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = ALLWINNER_R_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
allwinner_r_ads1299_board_config_is_complete(
    const allwinner_r_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != ALLWINNER_R_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != ALLWINNER_R_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != ALLWINNER_R_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != ALLWINNER_R_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != ALLWINNER_R_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != ALLWINNER_R_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
