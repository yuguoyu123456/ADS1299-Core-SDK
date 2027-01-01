#ifndef THEAD_XUANTIE_BOARD_ADS1299_CONFIG_H
#define THEAD_XUANTIE_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the THead_XuanTie port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the THead_XuanTie Vendor BSP / HAL SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified THead_XuanTie binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and THead_XuanTie Vendor BSP / HAL configuration.
 */

typedef int32_t thead_xuantie_board_resource_t;

#define THEAD_XUANTIE_BOARD_RESOURCE_UNASSIGNED ((thead_xuantie_board_resource_t)-1)

typedef struct {
    thead_xuantie_board_resource_t spi_instance;
    thead_xuantie_board_resource_t pin_cs;
    thead_xuantie_board_resource_t pin_drdy;
    thead_xuantie_board_resource_t pin_reset;
    thead_xuantie_board_resource_t pin_pwdn;
    thead_xuantie_board_resource_t pin_start;
    uint32_t spi_hz;
} thead_xuantie_ads1299_board_config_t;

/* Conservative bring-up clock. The THead_XuanTie Vendor BSP / HAL adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define THEAD_XUANTIE_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline thead_xuantie_ads1299_board_config_t
thead_xuantie_ads1299_board_config_default(void)
{
    thead_xuantie_ads1299_board_config_t cfg;
    cfg.spi_instance = THEAD_XUANTIE_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = THEAD_XUANTIE_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = THEAD_XUANTIE_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = THEAD_XUANTIE_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = THEAD_XUANTIE_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = THEAD_XUANTIE_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = THEAD_XUANTIE_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
thead_xuantie_ads1299_board_config_is_complete(
    const thead_xuantie_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != THEAD_XUANTIE_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != THEAD_XUANTIE_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != THEAD_XUANTIE_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != THEAD_XUANTIE_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != THEAD_XUANTIE_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != THEAD_XUANTIE_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
