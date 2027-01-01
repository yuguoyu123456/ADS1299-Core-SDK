#ifndef CC1352_BOARD_ADS1299_CONFIG_H
#define CC1352_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the CC1352 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the TI SimpleLink / TI Drivers SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified CC1352 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and TI SimpleLink / TI Drivers configuration.
 */

typedef int32_t cc1352_board_resource_t;

#define CC1352_BOARD_RESOURCE_UNASSIGNED ((cc1352_board_resource_t)-1)

typedef struct {
    cc1352_board_resource_t spi_instance;
    cc1352_board_resource_t pin_cs;
    cc1352_board_resource_t pin_drdy;
    cc1352_board_resource_t pin_reset;
    cc1352_board_resource_t pin_pwdn;
    cc1352_board_resource_t pin_start;
    uint32_t spi_hz;
} cc1352_ads1299_board_config_t;

/* Conservative bring-up clock. The TI SimpleLink / TI Drivers adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define CC1352_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline cc1352_ads1299_board_config_t
cc1352_ads1299_board_config_default(void)
{
    cc1352_ads1299_board_config_t cfg;
    cfg.spi_instance = CC1352_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = CC1352_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = CC1352_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = CC1352_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = CC1352_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = CC1352_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = CC1352_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
cc1352_ads1299_board_config_is_complete(
    const cc1352_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != CC1352_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != CC1352_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != CC1352_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != CC1352_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != CC1352_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != CC1352_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
