#ifndef NATIONS_M4_BOARD_ADS1299_CONFIG_H
#define NATIONS_M4_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the Nations_M4 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Nations_M4 Vendor BSP / HAL SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified Nations_M4 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Nations_M4 Vendor BSP / HAL configuration.
 */

typedef int32_t nations_m4_board_resource_t;

#define NATIONS_M4_BOARD_RESOURCE_UNASSIGNED ((nations_m4_board_resource_t)-1)

typedef struct {
    nations_m4_board_resource_t spi_instance;
    nations_m4_board_resource_t pin_cs;
    nations_m4_board_resource_t pin_drdy;
    nations_m4_board_resource_t pin_reset;
    nations_m4_board_resource_t pin_pwdn;
    nations_m4_board_resource_t pin_start;
    uint32_t spi_hz;
} nations_m4_ads1299_board_config_t;

/* Conservative bring-up clock. The Nations_M4 Vendor BSP / HAL adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define NATIONS_M4_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline nations_m4_ads1299_board_config_t
nations_m4_ads1299_board_config_default(void)
{
    nations_m4_ads1299_board_config_t cfg;
    cfg.spi_instance = NATIONS_M4_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = NATIONS_M4_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = NATIONS_M4_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = NATIONS_M4_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = NATIONS_M4_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = NATIONS_M4_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = NATIONS_M4_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
nations_m4_ads1299_board_config_is_complete(
    const nations_m4_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != NATIONS_M4_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != NATIONS_M4_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != NATIONS_M4_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != NATIONS_M4_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != NATIONS_M4_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != NATIONS_M4_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
