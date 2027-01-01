#ifndef KENDRYTE_K230_BOARD_ADS1299_CONFIG_H
#define KENDRYTE_K230_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the Kendryte_K230 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Kendryte_K230 Vendor BSP / HAL SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified Kendryte_K230 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Kendryte_K230 Vendor BSP / HAL configuration.
 */

typedef int32_t kendryte_k230_board_resource_t;

#define KENDRYTE_K230_BOARD_RESOURCE_UNASSIGNED ((kendryte_k230_board_resource_t)-1)

typedef struct {
    kendryte_k230_board_resource_t spi_instance;
    kendryte_k230_board_resource_t pin_cs;
    kendryte_k230_board_resource_t pin_drdy;
    kendryte_k230_board_resource_t pin_reset;
    kendryte_k230_board_resource_t pin_pwdn;
    kendryte_k230_board_resource_t pin_start;
    uint32_t spi_hz;
} kendryte_k230_ads1299_board_config_t;

/* Conservative bring-up clock. The Kendryte_K230 Vendor BSP / HAL adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define KENDRYTE_K230_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline kendryte_k230_ads1299_board_config_t
kendryte_k230_ads1299_board_config_default(void)
{
    kendryte_k230_ads1299_board_config_t cfg;
    cfg.spi_instance = KENDRYTE_K230_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = KENDRYTE_K230_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = KENDRYTE_K230_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = KENDRYTE_K230_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = KENDRYTE_K230_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = KENDRYTE_K230_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = KENDRYTE_K230_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
kendryte_k230_ads1299_board_config_is_complete(
    const kendryte_k230_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != KENDRYTE_K230_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != KENDRYTE_K230_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != KENDRYTE_K230_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != KENDRYTE_K230_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != KENDRYTE_K230_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != KENDRYTE_K230_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
