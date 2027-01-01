#ifndef RTL87XX_BOARD_ADS1299_CONFIG_H
#define RTL87XX_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the RTL87xx port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Realtek Ameba SDK SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified RTL87xx binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Realtek Ameba SDK configuration.
 */

typedef int32_t rtl87xx_board_resource_t;

#define RTL87XX_BOARD_RESOURCE_UNASSIGNED ((rtl87xx_board_resource_t)-1)

typedef struct {
    rtl87xx_board_resource_t spi_instance;
    rtl87xx_board_resource_t pin_cs;
    rtl87xx_board_resource_t pin_drdy;
    rtl87xx_board_resource_t pin_reset;
    rtl87xx_board_resource_t pin_pwdn;
    rtl87xx_board_resource_t pin_start;
    uint32_t spi_hz;
} rtl87xx_ads1299_board_config_t;

/* Conservative bring-up clock. The Realtek Ameba SDK adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define RTL87XX_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline rtl87xx_ads1299_board_config_t
rtl87xx_ads1299_board_config_default(void)
{
    rtl87xx_ads1299_board_config_t cfg;
    cfg.spi_instance = RTL87XX_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = RTL87XX_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = RTL87XX_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = RTL87XX_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = RTL87XX_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = RTL87XX_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = RTL87XX_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
rtl87xx_ads1299_board_config_is_complete(
    const rtl87xx_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != RTL87XX_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != RTL87XX_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != RTL87XX_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != RTL87XX_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != RTL87XX_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != RTL87XX_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
