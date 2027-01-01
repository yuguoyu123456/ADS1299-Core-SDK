#ifndef OPENHW_CV32_BOARD_ADS1299_CONFIG_H
#define OPENHW_CV32_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the OpenHW_CV32 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the OpenHW_CV32 Vendor BSP / HAL SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified OpenHW_CV32 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and OpenHW_CV32 Vendor BSP / HAL configuration.
 */

typedef int32_t openhw_cv32_board_resource_t;

#define OPENHW_CV32_BOARD_RESOURCE_UNASSIGNED ((openhw_cv32_board_resource_t)-1)

typedef struct {
    openhw_cv32_board_resource_t spi_instance;
    openhw_cv32_board_resource_t pin_cs;
    openhw_cv32_board_resource_t pin_drdy;
    openhw_cv32_board_resource_t pin_reset;
    openhw_cv32_board_resource_t pin_pwdn;
    openhw_cv32_board_resource_t pin_start;
    uint32_t spi_hz;
} openhw_cv32_ads1299_board_config_t;

/* Conservative bring-up clock. The OpenHW_CV32 Vendor BSP / HAL adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define OPENHW_CV32_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline openhw_cv32_ads1299_board_config_t
openhw_cv32_ads1299_board_config_default(void)
{
    openhw_cv32_ads1299_board_config_t cfg;
    cfg.spi_instance = OPENHW_CV32_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = OPENHW_CV32_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = OPENHW_CV32_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = OPENHW_CV32_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = OPENHW_CV32_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = OPENHW_CV32_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = OPENHW_CV32_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
openhw_cv32_ads1299_board_config_is_complete(
    const openhw_cv32_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != OPENHW_CV32_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != OPENHW_CV32_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != OPENHW_CV32_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != OPENHW_CV32_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != OPENHW_CV32_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != OPENHW_CV32_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
