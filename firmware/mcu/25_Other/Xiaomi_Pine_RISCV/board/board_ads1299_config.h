#ifndef XIAOMI_PINE_RISCV_BOARD_ADS1299_CONFIG_H
#define XIAOMI_PINE_RISCV_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the Xiaomi_Pine_RISCV port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Xiaomi_Pine_RISCV Vendor BSP / HAL SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified Xiaomi_Pine_RISCV binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Xiaomi_Pine_RISCV Vendor BSP / HAL configuration.
 */

typedef int32_t xiaomi_pine_riscv_board_resource_t;

#define XIAOMI_PINE_RISCV_BOARD_RESOURCE_UNASSIGNED ((xiaomi_pine_riscv_board_resource_t)-1)

typedef struct {
    xiaomi_pine_riscv_board_resource_t spi_instance;
    xiaomi_pine_riscv_board_resource_t pin_cs;
    xiaomi_pine_riscv_board_resource_t pin_drdy;
    xiaomi_pine_riscv_board_resource_t pin_reset;
    xiaomi_pine_riscv_board_resource_t pin_pwdn;
    xiaomi_pine_riscv_board_resource_t pin_start;
    uint32_t spi_hz;
} xiaomi_pine_riscv_ads1299_board_config_t;

/* Conservative bring-up clock. The Xiaomi_Pine_RISCV Vendor BSP / HAL adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define XIAOMI_PINE_RISCV_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline xiaomi_pine_riscv_ads1299_board_config_t
xiaomi_pine_riscv_ads1299_board_config_default(void)
{
    xiaomi_pine_riscv_ads1299_board_config_t cfg;
    cfg.spi_instance = XIAOMI_PINE_RISCV_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = XIAOMI_PINE_RISCV_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = XIAOMI_PINE_RISCV_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = XIAOMI_PINE_RISCV_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = XIAOMI_PINE_RISCV_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = XIAOMI_PINE_RISCV_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = XIAOMI_PINE_RISCV_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
xiaomi_pine_riscv_ads1299_board_config_is_complete(
    const xiaomi_pine_riscv_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != XIAOMI_PINE_RISCV_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != XIAOMI_PINE_RISCV_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != XIAOMI_PINE_RISCV_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != XIAOMI_PINE_RISCV_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != XIAOMI_PINE_RISCV_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != XIAOMI_PINE_RISCV_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
