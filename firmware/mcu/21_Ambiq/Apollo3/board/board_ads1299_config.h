#ifndef APOLLO3_BOARD_ADS1299_CONFIG_H
#define APOLLO3_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the Apollo3 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the AmbiqSuite SDK SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified Apollo3 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and AmbiqSuite SDK configuration.
 */

typedef int32_t apollo3_board_resource_t;

#define APOLLO3_BOARD_RESOURCE_UNASSIGNED ((apollo3_board_resource_t)-1)

typedef struct {
    apollo3_board_resource_t spi_instance;
    apollo3_board_resource_t pin_cs;
    apollo3_board_resource_t pin_drdy;
    apollo3_board_resource_t pin_reset;
    apollo3_board_resource_t pin_pwdn;
    apollo3_board_resource_t pin_start;
    uint32_t spi_hz;
} apollo3_ads1299_board_config_t;

/* Conservative bring-up clock. The AmbiqSuite SDK adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define APOLLO3_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline apollo3_ads1299_board_config_t
apollo3_ads1299_board_config_default(void)
{
    apollo3_ads1299_board_config_t cfg;
    cfg.spi_instance = APOLLO3_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = APOLLO3_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = APOLLO3_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = APOLLO3_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = APOLLO3_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = APOLLO3_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = APOLLO3_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
apollo3_ads1299_board_config_is_complete(
    const apollo3_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != APOLLO3_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != APOLLO3_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != APOLLO3_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != APOLLO3_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != APOLLO3_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != APOLLO3_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
