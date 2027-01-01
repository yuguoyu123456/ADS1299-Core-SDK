#ifndef APOLLO4_BOARD_ADS1299_CONFIG_H
#define APOLLO4_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the Apollo4 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the AmbiqSuite SDK SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified Apollo4 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and AmbiqSuite SDK configuration.
 */

typedef int32_t apollo4_board_resource_t;

#define APOLLO4_BOARD_RESOURCE_UNASSIGNED ((apollo4_board_resource_t)-1)

typedef struct {
    apollo4_board_resource_t spi_instance;
    apollo4_board_resource_t pin_cs;
    apollo4_board_resource_t pin_drdy;
    apollo4_board_resource_t pin_reset;
    apollo4_board_resource_t pin_pwdn;
    apollo4_board_resource_t pin_start;
    uint32_t spi_hz;
} apollo4_ads1299_board_config_t;

/* Conservative bring-up clock. The AmbiqSuite SDK adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define APOLLO4_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline apollo4_ads1299_board_config_t
apollo4_ads1299_board_config_default(void)
{
    apollo4_ads1299_board_config_t cfg;
    cfg.spi_instance = APOLLO4_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = APOLLO4_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = APOLLO4_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = APOLLO4_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = APOLLO4_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = APOLLO4_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = APOLLO4_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
apollo4_ads1299_board_config_is_complete(
    const apollo4_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != APOLLO4_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != APOLLO4_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != APOLLO4_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != APOLLO4_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != APOLLO4_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != APOLLO4_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
