#ifndef SIPEED_MAIX_RISCV_BOARD_ADS1299_CONFIG_H
#define SIPEED_MAIX_RISCV_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the Sipeed_Maix_RISCV port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Sipeed_Maix_RISCV Vendor BSP / HAL SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified Sipeed_Maix_RISCV binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Sipeed_Maix_RISCV Vendor BSP / HAL configuration.
 */

typedef int32_t sipeed_maix_riscv_board_resource_t;

#define SIPEED_MAIX_RISCV_BOARD_RESOURCE_UNASSIGNED ((sipeed_maix_riscv_board_resource_t)-1)

typedef struct {
    sipeed_maix_riscv_board_resource_t spi_instance;
    sipeed_maix_riscv_board_resource_t pin_cs;
    sipeed_maix_riscv_board_resource_t pin_drdy;
    sipeed_maix_riscv_board_resource_t pin_reset;
    sipeed_maix_riscv_board_resource_t pin_pwdn;
    sipeed_maix_riscv_board_resource_t pin_start;
    uint32_t spi_hz;
} sipeed_maix_riscv_ads1299_board_config_t;

/* Conservative bring-up clock. The Sipeed_Maix_RISCV Vendor BSP / HAL adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define SIPEED_MAIX_RISCV_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline sipeed_maix_riscv_ads1299_board_config_t
sipeed_maix_riscv_ads1299_board_config_default(void)
{
    sipeed_maix_riscv_ads1299_board_config_t cfg;
    cfg.spi_instance = SIPEED_MAIX_RISCV_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = SIPEED_MAIX_RISCV_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = SIPEED_MAIX_RISCV_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = SIPEED_MAIX_RISCV_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = SIPEED_MAIX_RISCV_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = SIPEED_MAIX_RISCV_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = SIPEED_MAIX_RISCV_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
sipeed_maix_riscv_ads1299_board_config_is_complete(
    const sipeed_maix_riscv_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != SIPEED_MAIX_RISCV_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != SIPEED_MAIX_RISCV_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != SIPEED_MAIX_RISCV_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != SIPEED_MAIX_RISCV_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != SIPEED_MAIX_RISCV_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != SIPEED_MAIX_RISCV_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
