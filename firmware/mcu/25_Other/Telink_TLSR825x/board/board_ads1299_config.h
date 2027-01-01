#ifndef TELINK_TLSR825X_BOARD_ADS1299_CONFIG_H
#define TELINK_TLSR825X_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the Telink_TLSR825x port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Telink BLE SDK (TLSR825x) SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified Telink_TLSR825x binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Telink BLE SDK (TLSR825x) configuration.
 */

typedef int32_t telink_tlsr825x_board_resource_t;

#define TELINK_TLSR825X_BOARD_RESOURCE_UNASSIGNED ((telink_tlsr825x_board_resource_t)-1)

typedef struct {
    telink_tlsr825x_board_resource_t spi_instance;
    telink_tlsr825x_board_resource_t pin_cs;
    telink_tlsr825x_board_resource_t pin_drdy;
    telink_tlsr825x_board_resource_t pin_reset;
    telink_tlsr825x_board_resource_t pin_pwdn;
    telink_tlsr825x_board_resource_t pin_start;
    uint32_t spi_hz;
} telink_tlsr825x_ads1299_board_config_t;

/* Conservative bring-up clock. The Telink BLE SDK (TLSR825x) adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define TELINK_TLSR825X_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline telink_tlsr825x_ads1299_board_config_t
telink_tlsr825x_ads1299_board_config_default(void)
{
    telink_tlsr825x_ads1299_board_config_t cfg;
    cfg.spi_instance = TELINK_TLSR825X_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = TELINK_TLSR825X_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = TELINK_TLSR825X_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = TELINK_TLSR825X_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = TELINK_TLSR825X_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = TELINK_TLSR825X_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = TELINK_TLSR825X_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
telink_tlsr825x_ads1299_board_config_is_complete(
    const telink_tlsr825x_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != TELINK_TLSR825X_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != TELINK_TLSR825X_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != TELINK_TLSR825X_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != TELINK_TLSR825X_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != TELINK_TLSR825X_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != TELINK_TLSR825X_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
