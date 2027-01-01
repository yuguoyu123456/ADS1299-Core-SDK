#ifndef CC26XX_BOARD_ADS1299_CONFIG_H
#define CC26XX_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the CC26xx port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the TI SimpleLink / TI Drivers SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified CC26xx binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and TI SimpleLink / TI Drivers configuration.
 */

typedef int32_t cc26xx_board_resource_t;

#define CC26XX_BOARD_RESOURCE_UNASSIGNED ((cc26xx_board_resource_t)-1)

typedef struct {
    cc26xx_board_resource_t spi_instance;
    cc26xx_board_resource_t pin_cs;
    cc26xx_board_resource_t pin_drdy;
    cc26xx_board_resource_t pin_reset;
    cc26xx_board_resource_t pin_pwdn;
    cc26xx_board_resource_t pin_start;
    uint32_t spi_hz;
} cc26xx_ads1299_board_config_t;

/* Conservative bring-up clock. The TI SimpleLink / TI Drivers adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define CC26XX_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline cc26xx_ads1299_board_config_t
cc26xx_ads1299_board_config_default(void)
{
    cc26xx_ads1299_board_config_t cfg;
    cfg.spi_instance = CC26XX_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = CC26XX_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = CC26XX_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = CC26XX_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = CC26XX_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = CC26XX_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = CC26XX_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
cc26xx_ads1299_board_config_is_complete(
    const cc26xx_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != CC26XX_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != CC26XX_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != CC26XX_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != CC26XX_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != CC26XX_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != CC26XX_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
