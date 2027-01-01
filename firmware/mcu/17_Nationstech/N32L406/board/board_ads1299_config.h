#ifndef N32L406_BOARD_ADS1299_CONFIG_H
#define N32L406_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the N32L406 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Nationstech N32 Firmware Library SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified N32L406 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Nationstech N32 Firmware Library configuration.
 */

typedef int32_t n32l406_board_resource_t;

#define N32L406_BOARD_RESOURCE_UNASSIGNED ((n32l406_board_resource_t)-1)

typedef struct {
    n32l406_board_resource_t spi_instance;
    n32l406_board_resource_t pin_cs;
    n32l406_board_resource_t pin_drdy;
    n32l406_board_resource_t pin_reset;
    n32l406_board_resource_t pin_pwdn;
    n32l406_board_resource_t pin_start;
    uint32_t spi_hz;
} n32l406_ads1299_board_config_t;

/* Conservative bring-up clock. The Nationstech N32 Firmware Library adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define N32L406_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline n32l406_ads1299_board_config_t
n32l406_ads1299_board_config_default(void)
{
    n32l406_ads1299_board_config_t cfg;
    cfg.spi_instance = N32L406_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = N32L406_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = N32L406_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = N32L406_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = N32L406_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = N32L406_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = N32L406_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
n32l406_ads1299_board_config_is_complete(
    const n32l406_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != N32L406_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != N32L406_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != N32L406_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != N32L406_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != N32L406_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != N32L406_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
