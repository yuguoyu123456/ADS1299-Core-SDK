#ifndef SYNERGY_BOARD_ADS1299_CONFIG_H
#define SYNERGY_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the Synergy port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Renesas Synergy Software Package (SSP) SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified Synergy binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Renesas Synergy Software Package (SSP) configuration.
 */

typedef int32_t synergy_board_resource_t;

#define SYNERGY_BOARD_RESOURCE_UNASSIGNED ((synergy_board_resource_t)-1)

typedef struct {
    synergy_board_resource_t spi_instance;
    synergy_board_resource_t pin_cs;
    synergy_board_resource_t pin_drdy;
    synergy_board_resource_t pin_reset;
    synergy_board_resource_t pin_pwdn;
    synergy_board_resource_t pin_start;
    uint32_t spi_hz;
} synergy_ads1299_board_config_t;

/* Conservative bring-up clock. The Renesas Synergy Software Package (SSP) adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define SYNERGY_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline synergy_ads1299_board_config_t
synergy_ads1299_board_config_default(void)
{
    synergy_ads1299_board_config_t cfg;
    cfg.spi_instance = SYNERGY_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = SYNERGY_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = SYNERGY_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = SYNERGY_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = SYNERGY_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = SYNERGY_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = SYNERGY_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
synergy_ads1299_board_config_is_complete(
    const synergy_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != SYNERGY_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != SYNERGY_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != SYNERGY_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != SYNERGY_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != SYNERGY_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != SYNERGY_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
