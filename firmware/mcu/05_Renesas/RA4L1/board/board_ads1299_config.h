#ifndef RA4L1_BOARD_ADS1299_CONFIG_H
#define RA4L1_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the RA4L1 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Renesas FSP SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified RA4L1 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Renesas FSP configuration.
 */

typedef int32_t ra4l1_board_resource_t;

#define RA4L1_BOARD_RESOURCE_UNASSIGNED ((ra4l1_board_resource_t)-1)

typedef struct {
    ra4l1_board_resource_t spi_instance;
    ra4l1_board_resource_t pin_cs;
    ra4l1_board_resource_t pin_drdy;
    ra4l1_board_resource_t pin_reset;
    ra4l1_board_resource_t pin_pwdn;
    ra4l1_board_resource_t pin_start;
    uint32_t spi_hz;
} ra4l1_ads1299_board_config_t;

/* Conservative bring-up clock. The Renesas FSP adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define RA4L1_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline ra4l1_ads1299_board_config_t
ra4l1_ads1299_board_config_default(void)
{
    ra4l1_ads1299_board_config_t cfg;
    cfg.spi_instance = RA4L1_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = RA4L1_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = RA4L1_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = RA4L1_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = RA4L1_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = RA4L1_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = RA4L1_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
ra4l1_ads1299_board_config_is_complete(
    const ra4l1_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != RA4L1_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != RA4L1_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != RA4L1_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != RA4L1_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != RA4L1_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != RA4L1_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
