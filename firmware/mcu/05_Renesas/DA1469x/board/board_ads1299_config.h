#ifndef DA1469X_BOARD_ADS1299_CONFIG_H
#define DA1469X_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the DA1469x port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Renesas SmartSnippets SDK (DA1469x) SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified DA1469x binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Renesas SmartSnippets SDK (DA1469x) configuration.
 */

typedef int32_t da1469x_board_resource_t;

#define DA1469X_BOARD_RESOURCE_UNASSIGNED ((da1469x_board_resource_t)-1)

typedef struct {
    da1469x_board_resource_t spi_instance;
    da1469x_board_resource_t pin_cs;
    da1469x_board_resource_t pin_drdy;
    da1469x_board_resource_t pin_reset;
    da1469x_board_resource_t pin_pwdn;
    da1469x_board_resource_t pin_start;
    uint32_t spi_hz;
} da1469x_ads1299_board_config_t;

/* Conservative bring-up clock. The Renesas SmartSnippets SDK (DA1469x) adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define DA1469X_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline da1469x_ads1299_board_config_t
da1469x_ads1299_board_config_default(void)
{
    da1469x_ads1299_board_config_t cfg;
    cfg.spi_instance = DA1469X_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = DA1469X_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = DA1469X_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = DA1469X_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = DA1469X_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = DA1469X_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = DA1469X_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
da1469x_ads1299_board_config_is_complete(
    const da1469x_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != DA1469X_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != DA1469X_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != DA1469X_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != DA1469X_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != DA1469X_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != DA1469X_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
