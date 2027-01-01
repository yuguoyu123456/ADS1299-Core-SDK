#ifndef HPM5300_BOARD_ADS1299_CONFIG_H
#define HPM5300_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the HPM5300 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the HPMicro hpm_sdk (RISC-V) SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified HPM5300 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and HPMicro hpm_sdk (RISC-V) configuration.
 */

typedef int32_t hpm5300_board_resource_t;

#define HPM5300_BOARD_RESOURCE_UNASSIGNED ((hpm5300_board_resource_t)-1)

typedef struct {
    hpm5300_board_resource_t spi_instance;
    hpm5300_board_resource_t pin_cs;
    hpm5300_board_resource_t pin_drdy;
    hpm5300_board_resource_t pin_reset;
    hpm5300_board_resource_t pin_pwdn;
    hpm5300_board_resource_t pin_start;
    uint32_t spi_hz;
} hpm5300_ads1299_board_config_t;

/* Conservative bring-up clock. The HPMicro hpm_sdk (RISC-V) adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define HPM5300_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline hpm5300_ads1299_board_config_t
hpm5300_ads1299_board_config_default(void)
{
    hpm5300_ads1299_board_config_t cfg;
    cfg.spi_instance = HPM5300_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = HPM5300_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = HPM5300_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = HPM5300_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = HPM5300_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = HPM5300_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = HPM5300_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
hpm5300_ads1299_board_config_is_complete(
    const hpm5300_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != HPM5300_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != HPM5300_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != HPM5300_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != HPM5300_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != HPM5300_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != HPM5300_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
