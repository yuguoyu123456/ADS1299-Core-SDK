#ifndef AIR32F103_BOARD_ADS1299_CONFIG_H
#define AIR32F103_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the Air32F103 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the AirM2M Official HAL / SDK SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified Air32F103 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and AirM2M Official HAL / SDK configuration.
 */

typedef int32_t air32f103_board_resource_t;

#define AIR32F103_BOARD_RESOURCE_UNASSIGNED ((air32f103_board_resource_t)-1)

typedef struct {
    air32f103_board_resource_t spi_instance;
    air32f103_board_resource_t pin_cs;
    air32f103_board_resource_t pin_drdy;
    air32f103_board_resource_t pin_reset;
    air32f103_board_resource_t pin_pwdn;
    air32f103_board_resource_t pin_start;
    uint32_t spi_hz;
} air32f103_ads1299_board_config_t;

/* Conservative bring-up clock. The AirM2M Official HAL / SDK adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define AIR32F103_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline air32f103_ads1299_board_config_t
air32f103_ads1299_board_config_default(void)
{
    air32f103_ads1299_board_config_t cfg;
    cfg.spi_instance = AIR32F103_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = AIR32F103_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = AIR32F103_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = AIR32F103_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = AIR32F103_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = AIR32F103_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = AIR32F103_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
air32f103_ads1299_board_config_is_complete(
    const air32f103_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != AIR32F103_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != AIR32F103_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != AIR32F103_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != AIR32F103_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != AIR32F103_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != AIR32F103_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
