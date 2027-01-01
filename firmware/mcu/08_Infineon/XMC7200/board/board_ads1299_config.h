#ifndef XMC7200_BOARD_ADS1299_CONFIG_H
#define XMC7200_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the XMC7200 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Infineon XMC Lib / ModusToolbox SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified XMC7200 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Infineon XMC Lib / ModusToolbox configuration.
 */

typedef int32_t xmc7200_board_resource_t;

#define XMC7200_BOARD_RESOURCE_UNASSIGNED ((xmc7200_board_resource_t)-1)

typedef struct {
    xmc7200_board_resource_t spi_instance;
    xmc7200_board_resource_t pin_cs;
    xmc7200_board_resource_t pin_drdy;
    xmc7200_board_resource_t pin_reset;
    xmc7200_board_resource_t pin_pwdn;
    xmc7200_board_resource_t pin_start;
    uint32_t spi_hz;
} xmc7200_ads1299_board_config_t;

/* Conservative bring-up clock. The Infineon XMC Lib / ModusToolbox adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define XMC7200_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline xmc7200_ads1299_board_config_t
xmc7200_ads1299_board_config_default(void)
{
    xmc7200_ads1299_board_config_t cfg;
    cfg.spi_instance = XMC7200_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = XMC7200_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = XMC7200_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = XMC7200_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = XMC7200_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = XMC7200_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = XMC7200_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
xmc7200_ads1299_board_config_is_complete(
    const xmc7200_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != XMC7200_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != XMC7200_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != XMC7200_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != XMC7200_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != XMC7200_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != XMC7200_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
