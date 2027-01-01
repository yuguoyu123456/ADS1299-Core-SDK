#ifndef APM32F407_BOARD_ADS1299_CONFIG_H
#define APM32F407_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the APM32F407 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Geehy APM32 SDK SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified APM32F407 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Geehy APM32 SDK configuration.
 */

typedef int32_t apm32f407_board_resource_t;

#define APM32F407_BOARD_RESOURCE_UNASSIGNED ((apm32f407_board_resource_t)-1)

typedef struct {
    apm32f407_board_resource_t spi_instance;
    apm32f407_board_resource_t pin_cs;
    apm32f407_board_resource_t pin_drdy;
    apm32f407_board_resource_t pin_reset;
    apm32f407_board_resource_t pin_pwdn;
    apm32f407_board_resource_t pin_start;
    uint32_t spi_hz;
} apm32f407_ads1299_board_config_t;

/* Conservative bring-up clock. The Geehy APM32 SDK adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define APM32F407_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline apm32f407_ads1299_board_config_t
apm32f407_ads1299_board_config_default(void)
{
    apm32f407_ads1299_board_config_t cfg;
    cfg.spi_instance = APM32F407_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = APM32F407_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = APM32F407_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = APM32F407_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = APM32F407_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = APM32F407_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = APM32F407_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
apm32f407_ads1299_board_config_is_complete(
    const apm32f407_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != APM32F407_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != APM32F407_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != APM32F407_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != APM32F407_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != APM32F407_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != APM32F407_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
