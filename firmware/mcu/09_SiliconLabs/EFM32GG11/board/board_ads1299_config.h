#ifndef EFM32GG11_BOARD_ADS1299_CONFIG_H
#define EFM32GG11_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the EFM32GG11 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Silicon Labs Gecko / Simplicity SDK SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified EFM32GG11 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Silicon Labs Gecko / Simplicity SDK configuration.
 */

typedef int32_t efm32gg11_board_resource_t;

#define EFM32GG11_BOARD_RESOURCE_UNASSIGNED ((efm32gg11_board_resource_t)-1)

typedef struct {
    efm32gg11_board_resource_t spi_instance;
    efm32gg11_board_resource_t pin_cs;
    efm32gg11_board_resource_t pin_drdy;
    efm32gg11_board_resource_t pin_reset;
    efm32gg11_board_resource_t pin_pwdn;
    efm32gg11_board_resource_t pin_start;
    uint32_t spi_hz;
} efm32gg11_ads1299_board_config_t;

/* Conservative bring-up clock. The Silicon Labs Gecko / Simplicity SDK adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define EFM32GG11_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline efm32gg11_ads1299_board_config_t
efm32gg11_ads1299_board_config_default(void)
{
    efm32gg11_ads1299_board_config_t cfg;
    cfg.spi_instance = EFM32GG11_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = EFM32GG11_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = EFM32GG11_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = EFM32GG11_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = EFM32GG11_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = EFM32GG11_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = EFM32GG11_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
efm32gg11_ads1299_board_config_is_complete(
    const efm32gg11_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != EFM32GG11_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != EFM32GG11_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != EFM32GG11_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != EFM32GG11_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != EFM32GG11_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != EFM32GG11_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
