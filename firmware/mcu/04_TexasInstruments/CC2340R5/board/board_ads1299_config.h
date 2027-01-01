#ifndef CC2340R5_BOARD_ADS1299_CONFIG_H
#define CC2340R5_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the CC2340R5 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the TI SimpleLink / TI Drivers SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified CC2340R5 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and TI SimpleLink / TI Drivers configuration.
 */

typedef int32_t cc2340r5_board_resource_t;

#define CC2340R5_BOARD_RESOURCE_UNASSIGNED ((cc2340r5_board_resource_t)-1)

typedef struct {
    cc2340r5_board_resource_t spi_instance;
    cc2340r5_board_resource_t pin_cs;
    cc2340r5_board_resource_t pin_drdy;
    cc2340r5_board_resource_t pin_reset;
    cc2340r5_board_resource_t pin_pwdn;
    cc2340r5_board_resource_t pin_start;
    uint32_t spi_hz;
} cc2340r5_ads1299_board_config_t;

/* Conservative bring-up clock. The TI SimpleLink / TI Drivers adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define CC2340R5_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline cc2340r5_ads1299_board_config_t
cc2340r5_ads1299_board_config_default(void)
{
    cc2340r5_ads1299_board_config_t cfg;
    cfg.spi_instance = CC2340R5_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = CC2340R5_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = CC2340R5_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = CC2340R5_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = CC2340R5_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = CC2340R5_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = CC2340R5_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
cc2340r5_ads1299_board_config_is_complete(
    const cc2340r5_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != CC2340R5_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != CC2340R5_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != CC2340R5_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != CC2340R5_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != CC2340R5_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != CC2340R5_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
