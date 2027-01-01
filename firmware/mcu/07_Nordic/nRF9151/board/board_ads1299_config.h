#ifndef NRF9151_BOARD_ADS1299_CONFIG_H
#define NRF9151_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the nRF9151 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Nordic nRF Connect SDK (Zephyr) SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified nRF9151 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Nordic nRF Connect SDK (Zephyr) configuration.
 */

typedef int32_t nrf9151_board_resource_t;

#define NRF9151_BOARD_RESOURCE_UNASSIGNED ((nrf9151_board_resource_t)-1)

typedef struct {
    nrf9151_board_resource_t spi_instance;
    nrf9151_board_resource_t pin_cs;
    nrf9151_board_resource_t pin_drdy;
    nrf9151_board_resource_t pin_reset;
    nrf9151_board_resource_t pin_pwdn;
    nrf9151_board_resource_t pin_start;
    uint32_t spi_hz;
} nrf9151_ads1299_board_config_t;

/* Conservative bring-up clock. The Nordic nRF Connect SDK (Zephyr) adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define NRF9151_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline nrf9151_ads1299_board_config_t
nrf9151_ads1299_board_config_default(void)
{
    nrf9151_ads1299_board_config_t cfg;
    cfg.spi_instance = NRF9151_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = NRF9151_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = NRF9151_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = NRF9151_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = NRF9151_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = NRF9151_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = NRF9151_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
nrf9151_ads1299_board_config_is_complete(
    const nrf9151_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != NRF9151_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != NRF9151_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != NRF9151_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != NRF9151_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != NRF9151_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != NRF9151_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
