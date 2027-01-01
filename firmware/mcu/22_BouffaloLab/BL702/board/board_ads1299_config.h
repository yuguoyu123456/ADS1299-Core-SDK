#ifndef BL702_BOARD_ADS1299_CONFIG_H
#define BL702_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the BL702 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Bouffalo SDK SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified BL702 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Bouffalo SDK configuration.
 */

typedef int32_t bl702_board_resource_t;

#define BL702_BOARD_RESOURCE_UNASSIGNED ((bl702_board_resource_t)-1)

typedef struct {
    bl702_board_resource_t spi_instance;
    bl702_board_resource_t pin_cs;
    bl702_board_resource_t pin_drdy;
    bl702_board_resource_t pin_reset;
    bl702_board_resource_t pin_pwdn;
    bl702_board_resource_t pin_start;
    uint32_t spi_hz;
} bl702_ads1299_board_config_t;

/* Conservative bring-up clock. The Bouffalo SDK adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define BL702_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline bl702_ads1299_board_config_t
bl702_ads1299_board_config_default(void)
{
    bl702_ads1299_board_config_t cfg;
    cfg.spi_instance = BL702_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = BL702_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = BL702_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = BL702_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = BL702_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = BL702_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = BL702_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
bl702_ads1299_board_config_is_complete(
    const bl702_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != BL702_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != BL702_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != BL702_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != BL702_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != BL702_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != BL702_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
