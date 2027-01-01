#ifndef TMS320F28379D_BOARD_ADS1299_CONFIG_H
#define TMS320F28379D_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the TMS320F28379D port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the TI C2000Ware DriverLib SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified TMS320F28379D binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and TI C2000Ware DriverLib configuration.
 */

typedef int32_t tms320f28379d_board_resource_t;

#define TMS320F28379D_BOARD_RESOURCE_UNASSIGNED ((tms320f28379d_board_resource_t)-1)

typedef struct {
    tms320f28379d_board_resource_t spi_instance;
    tms320f28379d_board_resource_t pin_cs;
    tms320f28379d_board_resource_t pin_drdy;
    tms320f28379d_board_resource_t pin_reset;
    tms320f28379d_board_resource_t pin_pwdn;
    tms320f28379d_board_resource_t pin_start;
    uint32_t spi_hz;
} tms320f28379d_ads1299_board_config_t;

/* Conservative bring-up clock. The TI C2000Ware DriverLib adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define TMS320F28379D_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline tms320f28379d_ads1299_board_config_t
tms320f28379d_ads1299_board_config_default(void)
{
    tms320f28379d_ads1299_board_config_t cfg;
    cfg.spi_instance = TMS320F28379D_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = TMS320F28379D_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = TMS320F28379D_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = TMS320F28379D_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = TMS320F28379D_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = TMS320F28379D_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = TMS320F28379D_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
tms320f28379d_ads1299_board_config_is_complete(
    const tms320f28379d_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != TMS320F28379D_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != TMS320F28379D_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != TMS320F28379D_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != TMS320F28379D_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != TMS320F28379D_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != TMS320F28379D_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
