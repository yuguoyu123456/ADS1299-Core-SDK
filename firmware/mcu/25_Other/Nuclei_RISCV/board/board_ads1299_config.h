#ifndef NUCLEI_RISCV_BOARD_ADS1299_CONFIG_H
#define NUCLEI_RISCV_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the Nuclei_RISCV port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Nuclei_RISCV Vendor BSP / HAL SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified Nuclei_RISCV binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Nuclei_RISCV Vendor BSP / HAL configuration.
 */

typedef int32_t nuclei_riscv_board_resource_t;

#define NUCLEI_RISCV_BOARD_RESOURCE_UNASSIGNED ((nuclei_riscv_board_resource_t)-1)

typedef struct {
    nuclei_riscv_board_resource_t spi_instance;
    nuclei_riscv_board_resource_t pin_cs;
    nuclei_riscv_board_resource_t pin_drdy;
    nuclei_riscv_board_resource_t pin_reset;
    nuclei_riscv_board_resource_t pin_pwdn;
    nuclei_riscv_board_resource_t pin_start;
    uint32_t spi_hz;
} nuclei_riscv_ads1299_board_config_t;

/* Conservative bring-up clock. The Nuclei_RISCV Vendor BSP / HAL adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define NUCLEI_RISCV_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline nuclei_riscv_ads1299_board_config_t
nuclei_riscv_ads1299_board_config_default(void)
{
    nuclei_riscv_ads1299_board_config_t cfg;
    cfg.spi_instance = NUCLEI_RISCV_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = NUCLEI_RISCV_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = NUCLEI_RISCV_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = NUCLEI_RISCV_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = NUCLEI_RISCV_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = NUCLEI_RISCV_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = NUCLEI_RISCV_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
nuclei_riscv_ads1299_board_config_is_complete(
    const nuclei_riscv_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != NUCLEI_RISCV_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != NUCLEI_RISCV_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != NUCLEI_RISCV_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != NUCLEI_RISCV_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != NUCLEI_RISCV_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != NUCLEI_RISCV_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
