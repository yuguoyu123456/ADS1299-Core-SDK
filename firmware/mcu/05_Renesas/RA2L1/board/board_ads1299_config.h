#ifndef RA2L1_BOARD_ADS1299_CONFIG_H
#define RA2L1_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the RA2L1 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Renesas FSP SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified RA2L1 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Renesas FSP configuration.
 */

typedef int32_t ra2l1_board_resource_t;

#define RA2L1_BOARD_RESOURCE_UNASSIGNED ((ra2l1_board_resource_t)-1)

typedef struct {
    ra2l1_board_resource_t spi_instance;
    ra2l1_board_resource_t pin_cs;
    ra2l1_board_resource_t pin_drdy;
    ra2l1_board_resource_t pin_reset;
    ra2l1_board_resource_t pin_pwdn;
    ra2l1_board_resource_t pin_start;
    uint32_t spi_hz;
} ra2l1_ads1299_board_config_t;

/* Conservative bring-up clock. The Renesas FSP adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define RA2L1_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline ra2l1_ads1299_board_config_t
ra2l1_ads1299_board_config_default(void)
{
    ra2l1_ads1299_board_config_t cfg;
    cfg.spi_instance = RA2L1_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = RA2L1_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = RA2L1_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = RA2L1_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = RA2L1_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = RA2L1_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = RA2L1_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
ra2l1_ads1299_board_config_is_complete(
    const ra2l1_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != RA2L1_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != RA2L1_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != RA2L1_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != RA2L1_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != RA2L1_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != RA2L1_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
