#ifndef BL616_BOARD_ADS1299_CONFIG_H
#define BL616_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the BL616 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Bouffalo SDK SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified BL616 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Bouffalo SDK configuration.
 */

typedef int32_t bl616_board_resource_t;

#define BL616_BOARD_RESOURCE_UNASSIGNED ((bl616_board_resource_t)-1)

typedef struct {
    bl616_board_resource_t spi_instance;
    bl616_board_resource_t pin_cs;
    bl616_board_resource_t pin_drdy;
    bl616_board_resource_t pin_reset;
    bl616_board_resource_t pin_pwdn;
    bl616_board_resource_t pin_start;
    uint32_t spi_hz;
} bl616_ads1299_board_config_t;

/* Conservative bring-up clock. The Bouffalo SDK adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define BL616_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline bl616_ads1299_board_config_t
bl616_ads1299_board_config_default(void)
{
    bl616_ads1299_board_config_t cfg;
    cfg.spi_instance = BL616_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = BL616_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = BL616_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = BL616_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = BL616_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = BL616_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = BL616_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
bl616_ads1299_board_config_is_complete(
    const bl616_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != BL616_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != BL616_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != BL616_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != BL616_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != BL616_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != BL616_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
