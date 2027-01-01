#ifndef MK66FN2M0_BOARD_ADS1299_CONFIG_H
#define MK66FN2M0_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the MK66FN2M0 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the NXP MCUXpresso SDK (DSPI) SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified MK66FN2M0 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and NXP MCUXpresso SDK (DSPI) configuration.
 */

typedef int32_t mk66fn2m0_board_resource_t;

#define MK66FN2M0_BOARD_RESOURCE_UNASSIGNED ((mk66fn2m0_board_resource_t)-1)

typedef struct {
    mk66fn2m0_board_resource_t spi_instance;
    mk66fn2m0_board_resource_t pin_cs;
    mk66fn2m0_board_resource_t pin_drdy;
    mk66fn2m0_board_resource_t pin_reset;
    mk66fn2m0_board_resource_t pin_pwdn;
    mk66fn2m0_board_resource_t pin_start;
    uint32_t spi_hz;
} mk66fn2m0_ads1299_board_config_t;

/* Conservative bring-up clock. The NXP MCUXpresso SDK (DSPI) adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define MK66FN2M0_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline mk66fn2m0_ads1299_board_config_t
mk66fn2m0_ads1299_board_config_default(void)
{
    mk66fn2m0_ads1299_board_config_t cfg;
    cfg.spi_instance = MK66FN2M0_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = MK66FN2M0_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = MK66FN2M0_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = MK66FN2M0_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = MK66FN2M0_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = MK66FN2M0_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = MK66FN2M0_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
mk66fn2m0_ads1299_board_config_is_complete(
    const mk66fn2m0_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != MK66FN2M0_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != MK66FN2M0_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != MK66FN2M0_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != MK66FN2M0_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != MK66FN2M0_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != MK66FN2M0_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
