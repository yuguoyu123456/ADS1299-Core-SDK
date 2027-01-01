#ifndef SAMD51_BOARD_ADS1299_CONFIG_H
#define SAMD51_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the SAMD51 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Microchip MPLAB Harmony v3 SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified SAMD51 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Microchip MPLAB Harmony v3 configuration.
 */

typedef int32_t samd51_board_resource_t;

#define SAMD51_BOARD_RESOURCE_UNASSIGNED ((samd51_board_resource_t)-1)

typedef struct {
    samd51_board_resource_t spi_instance;
    samd51_board_resource_t pin_cs;
    samd51_board_resource_t pin_drdy;
    samd51_board_resource_t pin_reset;
    samd51_board_resource_t pin_pwdn;
    samd51_board_resource_t pin_start;
    uint32_t spi_hz;
} samd51_ads1299_board_config_t;

/* Conservative bring-up clock. The Microchip MPLAB Harmony v3 adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define SAMD51_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline samd51_ads1299_board_config_t
samd51_ads1299_board_config_default(void)
{
    samd51_ads1299_board_config_t cfg;
    cfg.spi_instance = SAMD51_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = SAMD51_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = SAMD51_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = SAMD51_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = SAMD51_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = SAMD51_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = SAMD51_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
samd51_ads1299_board_config_is_complete(
    const samd51_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != SAMD51_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != SAMD51_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != SAMD51_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != SAMD51_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != SAMD51_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != SAMD51_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
