#ifndef AIR001_BOARD_ADS1299_CONFIG_H
#define AIR001_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the Air001 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the AirM2M Official HAL / SDK SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified Air001 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and AirM2M Official HAL / SDK configuration.
 */

typedef int32_t air001_board_resource_t;

#define AIR001_BOARD_RESOURCE_UNASSIGNED ((air001_board_resource_t)-1)

typedef struct {
    air001_board_resource_t spi_instance;
    air001_board_resource_t pin_cs;
    air001_board_resource_t pin_drdy;
    air001_board_resource_t pin_reset;
    air001_board_resource_t pin_pwdn;
    air001_board_resource_t pin_start;
    uint32_t spi_hz;
} air001_ads1299_board_config_t;

/* Conservative bring-up clock. The AirM2M Official HAL / SDK adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define AIR001_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline air001_ads1299_board_config_t
air001_ads1299_board_config_default(void)
{
    air001_ads1299_board_config_t cfg;
    cfg.spi_instance = AIR001_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = AIR001_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = AIR001_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = AIR001_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = AIR001_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = AIR001_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = AIR001_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
air001_ads1299_board_config_is_complete(
    const air001_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != AIR001_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != AIR001_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != AIR001_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != AIR001_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != AIR001_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != AIR001_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
