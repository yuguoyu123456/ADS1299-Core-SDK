#ifndef TXZ_BOARD_ADS1299_CONFIG_H
#define TXZ_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the TXZ port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Toshiba TXZ+ Peripheral Drivers SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified TXZ binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Toshiba TXZ+ Peripheral Drivers configuration.
 */

typedef int32_t txz_board_resource_t;

#define TXZ_BOARD_RESOURCE_UNASSIGNED ((txz_board_resource_t)-1)

typedef struct {
    txz_board_resource_t spi_instance;
    txz_board_resource_t pin_cs;
    txz_board_resource_t pin_drdy;
    txz_board_resource_t pin_reset;
    txz_board_resource_t pin_pwdn;
    txz_board_resource_t pin_start;
    uint32_t spi_hz;
} txz_ads1299_board_config_t;

/* Conservative bring-up clock. The Toshiba TXZ+ Peripheral Drivers adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define TXZ_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline txz_ads1299_board_config_t
txz_ads1299_board_config_default(void)
{
    txz_ads1299_board_config_t cfg;
    cfg.spi_instance = TXZ_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = TXZ_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = TXZ_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = TXZ_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = TXZ_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = TXZ_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = TXZ_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
txz_ads1299_board_config_is_complete(
    const txz_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != TXZ_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != TXZ_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != TXZ_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != TXZ_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != TXZ_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != TXZ_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
