#ifndef XMC4500_BOARD_ADS1299_CONFIG_H
#define XMC4500_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the XMC4500 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Infineon XMC Lib / ModusToolbox SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified XMC4500 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Infineon XMC Lib / ModusToolbox configuration.
 */

typedef int32_t xmc4500_board_resource_t;

#define XMC4500_BOARD_RESOURCE_UNASSIGNED ((xmc4500_board_resource_t)-1)

typedef struct {
    xmc4500_board_resource_t spi_instance;
    xmc4500_board_resource_t pin_cs;
    xmc4500_board_resource_t pin_drdy;
    xmc4500_board_resource_t pin_reset;
    xmc4500_board_resource_t pin_pwdn;
    xmc4500_board_resource_t pin_start;
    uint32_t spi_hz;
} xmc4500_ads1299_board_config_t;

/* Conservative bring-up clock. The Infineon XMC Lib / ModusToolbox adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define XMC4500_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline xmc4500_ads1299_board_config_t
xmc4500_ads1299_board_config_default(void)
{
    xmc4500_ads1299_board_config_t cfg;
    cfg.spi_instance = XMC4500_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = XMC4500_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = XMC4500_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = XMC4500_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = XMC4500_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = XMC4500_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = XMC4500_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
xmc4500_ads1299_board_config_is_complete(
    const xmc4500_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != XMC4500_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != XMC4500_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != XMC4500_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != XMC4500_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != XMC4500_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != XMC4500_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
