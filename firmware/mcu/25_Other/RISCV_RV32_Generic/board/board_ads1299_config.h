#ifndef RISCV_RV32_GENERIC_BOARD_ADS1299_CONFIG_H
#define RISCV_RV32_GENERIC_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the RISCV_RV32_Generic port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the RISCV_RV32_Generic Vendor BSP / HAL SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified RISCV_RV32_Generic binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and RISCV_RV32_Generic Vendor BSP / HAL configuration.
 */

typedef int32_t riscv_rv32_generic_board_resource_t;

#define RISCV_RV32_GENERIC_BOARD_RESOURCE_UNASSIGNED ((riscv_rv32_generic_board_resource_t)-1)

typedef struct {
    riscv_rv32_generic_board_resource_t spi_instance;
    riscv_rv32_generic_board_resource_t pin_cs;
    riscv_rv32_generic_board_resource_t pin_drdy;
    riscv_rv32_generic_board_resource_t pin_reset;
    riscv_rv32_generic_board_resource_t pin_pwdn;
    riscv_rv32_generic_board_resource_t pin_start;
    uint32_t spi_hz;
} riscv_rv32_generic_ads1299_board_config_t;

/* Conservative bring-up clock. The RISCV_RV32_Generic Vendor BSP / HAL adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define RISCV_RV32_GENERIC_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline riscv_rv32_generic_ads1299_board_config_t
riscv_rv32_generic_ads1299_board_config_default(void)
{
    riscv_rv32_generic_ads1299_board_config_t cfg;
    cfg.spi_instance = RISCV_RV32_GENERIC_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = RISCV_RV32_GENERIC_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = RISCV_RV32_GENERIC_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = RISCV_RV32_GENERIC_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = RISCV_RV32_GENERIC_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = RISCV_RV32_GENERIC_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = RISCV_RV32_GENERIC_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
riscv_rv32_generic_ads1299_board_config_is_complete(
    const riscv_rv32_generic_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != RISCV_RV32_GENERIC_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != RISCV_RV32_GENERIC_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != RISCV_RV32_GENERIC_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != RISCV_RV32_GENERIC_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != RISCV_RV32_GENERIC_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != RISCV_RV32_GENERIC_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
