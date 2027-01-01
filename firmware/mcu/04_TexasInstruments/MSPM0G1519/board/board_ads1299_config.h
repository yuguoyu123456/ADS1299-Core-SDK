#ifndef MSPM0G1519_BOARD_ADS1299_CONFIG_H
#define MSPM0G1519_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the MSPM0G1519 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the TI MSPM0 SDK DriverLib SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified MSPM0G1519 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and TI MSPM0 SDK DriverLib configuration.
 */

typedef int32_t mspm0g1519_board_resource_t;

#define MSPM0G1519_BOARD_RESOURCE_UNASSIGNED ((mspm0g1519_board_resource_t)-1)

typedef struct {
    mspm0g1519_board_resource_t spi_instance;
    mspm0g1519_board_resource_t pin_cs;
    mspm0g1519_board_resource_t pin_drdy;
    mspm0g1519_board_resource_t pin_reset;
    mspm0g1519_board_resource_t pin_pwdn;
    mspm0g1519_board_resource_t pin_start;
    uint32_t spi_hz;
} mspm0g1519_ads1299_board_config_t;

/* Conservative bring-up clock. The TI MSPM0 SDK DriverLib adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define MSPM0G1519_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline mspm0g1519_ads1299_board_config_t
mspm0g1519_ads1299_board_config_default(void)
{
    mspm0g1519_ads1299_board_config_t cfg;
    cfg.spi_instance = MSPM0G1519_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = MSPM0G1519_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = MSPM0G1519_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = MSPM0G1519_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = MSPM0G1519_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = MSPM0G1519_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = MSPM0G1519_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
mspm0g1519_ads1299_board_config_is_complete(
    const mspm0g1519_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != MSPM0G1519_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != MSPM0G1519_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != MSPM0G1519_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != MSPM0G1519_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != MSPM0G1519_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != MSPM0G1519_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
