#ifndef MSPM0L1306_BOARD_ADS1299_CONFIG_H
#define MSPM0L1306_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the MSPM0L1306 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the TI MSPM0 SDK DriverLib SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified MSPM0L1306 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and TI MSPM0 SDK DriverLib configuration.
 */

typedef int32_t mspm0l1306_board_resource_t;

#define MSPM0L1306_BOARD_RESOURCE_UNASSIGNED ((mspm0l1306_board_resource_t)-1)

typedef struct {
    mspm0l1306_board_resource_t spi_instance;
    mspm0l1306_board_resource_t pin_cs;
    mspm0l1306_board_resource_t pin_drdy;
    mspm0l1306_board_resource_t pin_reset;
    mspm0l1306_board_resource_t pin_pwdn;
    mspm0l1306_board_resource_t pin_start;
    uint32_t spi_hz;
} mspm0l1306_ads1299_board_config_t;

/* Conservative bring-up clock. The TI MSPM0 SDK DriverLib adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define MSPM0L1306_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline mspm0l1306_ads1299_board_config_t
mspm0l1306_ads1299_board_config_default(void)
{
    mspm0l1306_ads1299_board_config_t cfg;
    cfg.spi_instance = MSPM0L1306_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = MSPM0L1306_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = MSPM0L1306_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = MSPM0L1306_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = MSPM0L1306_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = MSPM0L1306_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = MSPM0L1306_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
mspm0l1306_ads1299_board_config_is_complete(
    const mspm0l1306_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != MSPM0L1306_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != MSPM0L1306_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != MSPM0L1306_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != MSPM0L1306_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != MSPM0L1306_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != MSPM0L1306_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
