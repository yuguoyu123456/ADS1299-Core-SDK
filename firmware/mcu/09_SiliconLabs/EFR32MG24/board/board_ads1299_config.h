#ifndef EFR32MG24_BOARD_ADS1299_CONFIG_H
#define EFR32MG24_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the EFR32MG24 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Silicon Labs Gecko / Simplicity SDK SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified EFR32MG24 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Silicon Labs Gecko / Simplicity SDK configuration.
 */

typedef int32_t efr32mg24_board_resource_t;

#define EFR32MG24_BOARD_RESOURCE_UNASSIGNED ((efr32mg24_board_resource_t)-1)

typedef struct {
    efr32mg24_board_resource_t spi_instance;
    efr32mg24_board_resource_t pin_cs;
    efr32mg24_board_resource_t pin_drdy;
    efr32mg24_board_resource_t pin_reset;
    efr32mg24_board_resource_t pin_pwdn;
    efr32mg24_board_resource_t pin_start;
    uint32_t spi_hz;
} efr32mg24_ads1299_board_config_t;

/* Conservative bring-up clock. The Silicon Labs Gecko / Simplicity SDK adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define EFR32MG24_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline efr32mg24_ads1299_board_config_t
efr32mg24_ads1299_board_config_default(void)
{
    efr32mg24_ads1299_board_config_t cfg;
    cfg.spi_instance = EFR32MG24_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = EFR32MG24_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = EFR32MG24_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = EFR32MG24_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = EFR32MG24_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = EFR32MG24_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = EFR32MG24_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
efr32mg24_ads1299_board_config_is_complete(
    const efr32mg24_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != EFR32MG24_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != EFR32MG24_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != EFR32MG24_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != EFR32MG24_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != EFR32MG24_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != EFR32MG24_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
