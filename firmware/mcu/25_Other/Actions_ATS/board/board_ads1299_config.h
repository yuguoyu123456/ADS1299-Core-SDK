#ifndef ACTIONS_ATS_BOARD_ADS1299_CONFIG_H
#define ACTIONS_ATS_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the Actions_ATS port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Actions_ATS Vendor BSP / HAL SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified Actions_ATS binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Actions_ATS Vendor BSP / HAL configuration.
 */

typedef int32_t actions_ats_board_resource_t;

#define ACTIONS_ATS_BOARD_RESOURCE_UNASSIGNED ((actions_ats_board_resource_t)-1)

typedef struct {
    actions_ats_board_resource_t spi_instance;
    actions_ats_board_resource_t pin_cs;
    actions_ats_board_resource_t pin_drdy;
    actions_ats_board_resource_t pin_reset;
    actions_ats_board_resource_t pin_pwdn;
    actions_ats_board_resource_t pin_start;
    uint32_t spi_hz;
} actions_ats_ads1299_board_config_t;

/* Conservative bring-up clock. The Actions_ATS Vendor BSP / HAL adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define ACTIONS_ATS_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline actions_ats_ads1299_board_config_t
actions_ats_ads1299_board_config_default(void)
{
    actions_ats_ads1299_board_config_t cfg;
    cfg.spi_instance = ACTIONS_ATS_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = ACTIONS_ATS_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = ACTIONS_ATS_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = ACTIONS_ATS_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = ACTIONS_ATS_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = ACTIONS_ATS_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = ACTIONS_ATS_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
actions_ats_ads1299_board_config_is_complete(
    const actions_ats_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != ACTIONS_ATS_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != ACTIONS_ATS_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != ACTIONS_ATS_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != ACTIONS_ATS_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != ACTIONS_ATS_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != ACTIONS_ATS_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
