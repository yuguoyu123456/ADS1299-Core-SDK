#ifndef RA8D1_BOARD_ADS1299_CONFIG_H
#define RA8D1_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the RA8D1 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Renesas FSP SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified RA8D1 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Renesas FSP configuration.
 */

typedef int32_t ra8d1_board_resource_t;

#define RA8D1_BOARD_RESOURCE_UNASSIGNED ((ra8d1_board_resource_t)-1)

typedef struct {
    ra8d1_board_resource_t spi_instance;
    ra8d1_board_resource_t pin_cs;
    ra8d1_board_resource_t pin_drdy;
    ra8d1_board_resource_t pin_reset;
    ra8d1_board_resource_t pin_pwdn;
    ra8d1_board_resource_t pin_start;
    uint32_t spi_hz;
} ra8d1_ads1299_board_config_t;

/* Conservative bring-up clock. The Renesas FSP adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define RA8D1_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline ra8d1_ads1299_board_config_t
ra8d1_ads1299_board_config_default(void)
{
    ra8d1_ads1299_board_config_t cfg;
    cfg.spi_instance = RA8D1_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = RA8D1_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = RA8D1_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = RA8D1_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = RA8D1_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = RA8D1_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = RA8D1_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
ra8d1_ads1299_board_config_is_complete(
    const ra8d1_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != RA8D1_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != RA8D1_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != RA8D1_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != RA8D1_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != RA8D1_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != RA8D1_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
