#ifndef SAMV71_BOARD_ADS1299_CONFIG_H
#define SAMV71_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the SAMV71 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Microchip MPLAB Harmony v3 SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified SAMV71 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Microchip MPLAB Harmony v3 configuration.
 */

typedef int32_t samv71_board_resource_t;

#define SAMV71_BOARD_RESOURCE_UNASSIGNED ((samv71_board_resource_t)-1)

typedef struct {
    samv71_board_resource_t spi_instance;
    samv71_board_resource_t pin_cs;
    samv71_board_resource_t pin_drdy;
    samv71_board_resource_t pin_reset;
    samv71_board_resource_t pin_pwdn;
    samv71_board_resource_t pin_start;
    uint32_t spi_hz;
} samv71_ads1299_board_config_t;

/* Conservative bring-up clock. The Microchip MPLAB Harmony v3 adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define SAMV71_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline samv71_ads1299_board_config_t
samv71_ads1299_board_config_default(void)
{
    samv71_ads1299_board_config_t cfg;
    cfg.spi_instance = SAMV71_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = SAMV71_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = SAMV71_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = SAMV71_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = SAMV71_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = SAMV71_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = SAMV71_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
samv71_ads1299_board_config_is_complete(
    const samv71_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != SAMV71_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != SAMV71_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != SAMV71_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != SAMV71_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != SAMV71_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != SAMV71_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
