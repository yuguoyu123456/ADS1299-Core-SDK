#ifndef RX72N_BOARD_ADS1299_CONFIG_H
#define RX72N_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the RX72N port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Renesas RX Driver Package / FIT SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified RX72N binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Renesas RX Driver Package / FIT configuration.
 */

typedef int32_t rx72n_board_resource_t;

#define RX72N_BOARD_RESOURCE_UNASSIGNED ((rx72n_board_resource_t)-1)

typedef struct {
    rx72n_board_resource_t spi_instance;
    rx72n_board_resource_t pin_cs;
    rx72n_board_resource_t pin_drdy;
    rx72n_board_resource_t pin_reset;
    rx72n_board_resource_t pin_pwdn;
    rx72n_board_resource_t pin_start;
    uint32_t spi_hz;
} rx72n_ads1299_board_config_t;

/* Conservative bring-up clock. The Renesas RX Driver Package / FIT adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define RX72N_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline rx72n_ads1299_board_config_t
rx72n_ads1299_board_config_default(void)
{
    rx72n_ads1299_board_config_t cfg;
    cfg.spi_instance = RX72N_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = RX72N_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = RX72N_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = RX72N_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = RX72N_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = RX72N_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = RX72N_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
rx72n_ads1299_board_config_is_complete(
    const rx72n_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != RX72N_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != RX72N_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != RX72N_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != RX72N_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != RX72N_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != RX72N_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
