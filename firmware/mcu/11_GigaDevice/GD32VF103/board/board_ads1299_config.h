#ifndef GD32VF103_BOARD_ADS1299_CONFIG_H
#define GD32VF103_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the GD32VF103 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the GigaDevice GD32 Firmware Library SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified GD32VF103 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and GigaDevice GD32 Firmware Library configuration.
 */

typedef int32_t gd32vf103_board_resource_t;

#define GD32VF103_BOARD_RESOURCE_UNASSIGNED ((gd32vf103_board_resource_t)-1)

typedef struct {
    gd32vf103_board_resource_t spi_instance;
    gd32vf103_board_resource_t pin_cs;
    gd32vf103_board_resource_t pin_drdy;
    gd32vf103_board_resource_t pin_reset;
    gd32vf103_board_resource_t pin_pwdn;
    gd32vf103_board_resource_t pin_start;
    uint32_t spi_hz;
} gd32vf103_ads1299_board_config_t;

/* Conservative bring-up clock. The GigaDevice GD32 Firmware Library adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define GD32VF103_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline gd32vf103_ads1299_board_config_t
gd32vf103_ads1299_board_config_default(void)
{
    gd32vf103_ads1299_board_config_t cfg;
    cfg.spi_instance = GD32VF103_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = GD32VF103_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = GD32VF103_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = GD32VF103_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = GD32VF103_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = GD32VF103_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = GD32VF103_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
gd32vf103_ads1299_board_config_is_complete(
    const gd32vf103_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != GD32VF103_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != GD32VF103_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != GD32VF103_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != GD32VF103_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != GD32VF103_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != GD32VF103_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
