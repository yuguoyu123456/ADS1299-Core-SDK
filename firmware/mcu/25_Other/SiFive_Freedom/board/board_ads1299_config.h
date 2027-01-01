#ifndef SIFIVE_FREEDOM_BOARD_ADS1299_CONFIG_H
#define SIFIVE_FREEDOM_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the SiFive_Freedom port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the SiFive Freedom E SDK (Freedom Metal) SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified SiFive_Freedom binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and SiFive Freedom E SDK (Freedom Metal) configuration.
 */

typedef int32_t sifive_freedom_board_resource_t;

#define SIFIVE_FREEDOM_BOARD_RESOURCE_UNASSIGNED ((sifive_freedom_board_resource_t)-1)

typedef struct {
    sifive_freedom_board_resource_t spi_instance;
    sifive_freedom_board_resource_t pin_cs;
    sifive_freedom_board_resource_t pin_drdy;
    sifive_freedom_board_resource_t pin_reset;
    sifive_freedom_board_resource_t pin_pwdn;
    sifive_freedom_board_resource_t pin_start;
    uint32_t spi_hz;
} sifive_freedom_ads1299_board_config_t;

/* Conservative bring-up clock. The SiFive Freedom E SDK (Freedom Metal) adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define SIFIVE_FREEDOM_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline sifive_freedom_ads1299_board_config_t
sifive_freedom_ads1299_board_config_default(void)
{
    sifive_freedom_ads1299_board_config_t cfg;
    cfg.spi_instance = SIFIVE_FREEDOM_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = SIFIVE_FREEDOM_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = SIFIVE_FREEDOM_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = SIFIVE_FREEDOM_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = SIFIVE_FREEDOM_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = SIFIVE_FREEDOM_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = SIFIVE_FREEDOM_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
sifive_freedom_ads1299_board_config_is_complete(
    const sifive_freedom_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != SIFIVE_FREEDOM_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != SIFIVE_FREEDOM_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != SIFIVE_FREEDOM_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != SIFIVE_FREEDOM_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != SIFIVE_FREEDOM_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != SIFIVE_FREEDOM_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
