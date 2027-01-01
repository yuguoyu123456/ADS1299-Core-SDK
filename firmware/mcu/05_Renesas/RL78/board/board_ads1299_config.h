#ifndef RL78_BOARD_ADS1299_CONFIG_H
#define RL78_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the RL78 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Renesas RL78 Smart Configurator SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified RL78 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Renesas RL78 Smart Configurator configuration.
 */

typedef int32_t rl78_board_resource_t;

#define RL78_BOARD_RESOURCE_UNASSIGNED ((rl78_board_resource_t)-1)

typedef struct {
    rl78_board_resource_t spi_instance;
    rl78_board_resource_t pin_cs;
    rl78_board_resource_t pin_drdy;
    rl78_board_resource_t pin_reset;
    rl78_board_resource_t pin_pwdn;
    rl78_board_resource_t pin_start;
    uint32_t spi_hz;
} rl78_ads1299_board_config_t;

/* Conservative bring-up clock. The Renesas RL78 Smart Configurator adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define RL78_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline rl78_ads1299_board_config_t
rl78_ads1299_board_config_default(void)
{
    rl78_ads1299_board_config_t cfg;
    cfg.spi_instance = RL78_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = RL78_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = RL78_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = RL78_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = RL78_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = RL78_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = RL78_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
rl78_ads1299_board_config_is_complete(
    const rl78_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != RL78_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != RL78_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != RL78_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != RL78_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != RL78_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != RL78_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
