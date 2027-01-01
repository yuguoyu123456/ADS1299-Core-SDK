#ifndef APOLLO510_BOARD_ADS1299_CONFIG_H
#define APOLLO510_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the Apollo510 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the AmbiqSuite SDK SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified Apollo510 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and AmbiqSuite SDK configuration.
 */

typedef int32_t apollo510_board_resource_t;

#define APOLLO510_BOARD_RESOURCE_UNASSIGNED ((apollo510_board_resource_t)-1)

typedef struct {
    apollo510_board_resource_t spi_instance;
    apollo510_board_resource_t pin_cs;
    apollo510_board_resource_t pin_drdy;
    apollo510_board_resource_t pin_reset;
    apollo510_board_resource_t pin_pwdn;
    apollo510_board_resource_t pin_start;
    uint32_t spi_hz;
} apollo510_ads1299_board_config_t;

/* Conservative bring-up clock. The AmbiqSuite SDK adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define APOLLO510_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline apollo510_ads1299_board_config_t
apollo510_ads1299_board_config_default(void)
{
    apollo510_ads1299_board_config_t cfg;
    cfg.spi_instance = APOLLO510_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = APOLLO510_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = APOLLO510_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = APOLLO510_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = APOLLO510_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = APOLLO510_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = APOLLO510_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
apollo510_ads1299_board_config_is_complete(
    const apollo510_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != APOLLO510_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != APOLLO510_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != APOLLO510_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != APOLLO510_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != APOLLO510_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != APOLLO510_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
