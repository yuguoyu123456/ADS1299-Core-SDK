#ifndef EFR32BG22_BOARD_ADS1299_CONFIG_H
#define EFR32BG22_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the EFR32BG22 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Silicon Labs Gecko / Simplicity SDK SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified EFR32BG22 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Silicon Labs Gecko / Simplicity SDK configuration.
 */

typedef int32_t efr32bg22_board_resource_t;

#define EFR32BG22_BOARD_RESOURCE_UNASSIGNED ((efr32bg22_board_resource_t)-1)

typedef struct {
    efr32bg22_board_resource_t spi_instance;
    efr32bg22_board_resource_t pin_cs;
    efr32bg22_board_resource_t pin_drdy;
    efr32bg22_board_resource_t pin_reset;
    efr32bg22_board_resource_t pin_pwdn;
    efr32bg22_board_resource_t pin_start;
    uint32_t spi_hz;
} efr32bg22_ads1299_board_config_t;

/* Conservative bring-up clock. The Silicon Labs Gecko / Simplicity SDK adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define EFR32BG22_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline efr32bg22_ads1299_board_config_t
efr32bg22_ads1299_board_config_default(void)
{
    efr32bg22_ads1299_board_config_t cfg;
    cfg.spi_instance = EFR32BG22_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = EFR32BG22_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = EFR32BG22_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = EFR32BG22_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = EFR32BG22_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = EFR32BG22_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = EFR32BG22_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
efr32bg22_ads1299_board_config_is_complete(
    const efr32bg22_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != EFR32BG22_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != EFR32BG22_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != EFR32BG22_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != EFR32BG22_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != EFR32BG22_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != EFR32BG22_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
