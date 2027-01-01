#ifndef CH32V003_BOARD_ADS1299_CONFIG_H
#define CH32V003_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the CH32V003 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the WCH EVT SDK SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified CH32V003 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and WCH EVT SDK configuration.
 */

typedef int32_t ch32v003_board_resource_t;

#define CH32V003_BOARD_RESOURCE_UNASSIGNED ((ch32v003_board_resource_t)-1)

typedef struct {
    ch32v003_board_resource_t spi_instance;
    ch32v003_board_resource_t pin_cs;
    ch32v003_board_resource_t pin_drdy;
    ch32v003_board_resource_t pin_reset;
    ch32v003_board_resource_t pin_pwdn;
    ch32v003_board_resource_t pin_start;
    uint32_t spi_hz;
} ch32v003_ads1299_board_config_t;

/* Conservative bring-up clock. The WCH EVT SDK adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define CH32V003_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline ch32v003_ads1299_board_config_t
ch32v003_ads1299_board_config_default(void)
{
    ch32v003_ads1299_board_config_t cfg;
    cfg.spi_instance = CH32V003_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = CH32V003_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = CH32V003_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = CH32V003_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = CH32V003_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = CH32V003_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = CH32V003_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
ch32v003_ads1299_board_config_is_complete(
    const ch32v003_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != CH32V003_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != CH32V003_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != CH32V003_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != CH32V003_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != CH32V003_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != CH32V003_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
