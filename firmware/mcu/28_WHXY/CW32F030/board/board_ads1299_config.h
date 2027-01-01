#ifndef CW32F030_BOARD_ADS1299_CONFIG_H
#define CW32F030_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the CW32F030 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the WHXY CW32 Standard Peripheral Library SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified CW32F030 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and WHXY CW32 Standard Peripheral Library configuration.
 */

typedef int32_t cw32f030_board_resource_t;

#define CW32F030_BOARD_RESOURCE_UNASSIGNED ((cw32f030_board_resource_t)-1)

typedef struct {
    cw32f030_board_resource_t spi_instance;
    cw32f030_board_resource_t pin_cs;
    cw32f030_board_resource_t pin_drdy;
    cw32f030_board_resource_t pin_reset;
    cw32f030_board_resource_t pin_pwdn;
    cw32f030_board_resource_t pin_start;
    uint32_t spi_hz;
} cw32f030_ads1299_board_config_t;

/* Conservative bring-up clock. The WHXY CW32 Standard Peripheral Library adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define CW32F030_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline cw32f030_ads1299_board_config_t
cw32f030_ads1299_board_config_default(void)
{
    cw32f030_ads1299_board_config_t cfg;
    cfg.spi_instance = CW32F030_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = CW32F030_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = CW32F030_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = CW32F030_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = CW32F030_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = CW32F030_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = CW32F030_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
cw32f030_ads1299_board_config_is_complete(
    const cw32f030_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != CW32F030_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != CW32F030_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != CW32F030_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != CW32F030_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != CW32F030_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != CW32F030_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
