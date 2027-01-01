#ifndef HPM6200_BOARD_ADS1299_CONFIG_H
#define HPM6200_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the HPM6200 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the HPMicro hpm_sdk (RISC-V) SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified HPM6200 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and HPMicro hpm_sdk (RISC-V) configuration.
 */

typedef int32_t hpm6200_board_resource_t;

#define HPM6200_BOARD_RESOURCE_UNASSIGNED ((hpm6200_board_resource_t)-1)

typedef struct {
    hpm6200_board_resource_t spi_instance;
    hpm6200_board_resource_t pin_cs;
    hpm6200_board_resource_t pin_drdy;
    hpm6200_board_resource_t pin_reset;
    hpm6200_board_resource_t pin_pwdn;
    hpm6200_board_resource_t pin_start;
    uint32_t spi_hz;
} hpm6200_ads1299_board_config_t;

/* Conservative bring-up clock. The HPMicro hpm_sdk (RISC-V) adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define HPM6200_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline hpm6200_ads1299_board_config_t
hpm6200_ads1299_board_config_default(void)
{
    hpm6200_ads1299_board_config_t cfg;
    cfg.spi_instance = HPM6200_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = HPM6200_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = HPM6200_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = HPM6200_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = HPM6200_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = HPM6200_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = HPM6200_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
hpm6200_ads1299_board_config_is_complete(
    const hpm6200_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != HPM6200_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != HPM6200_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != HPM6200_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != HPM6200_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != HPM6200_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != HPM6200_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
