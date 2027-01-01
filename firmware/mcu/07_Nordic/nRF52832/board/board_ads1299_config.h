#ifndef NRF52832_BOARD_ADS1299_CONFIG_H
#define NRF52832_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the nRF52832 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Nordic nRF Connect SDK (Zephyr) SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified nRF52832 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Nordic nRF Connect SDK (Zephyr) configuration.
 */

typedef int32_t nrf52832_board_resource_t;

#define NRF52832_BOARD_RESOURCE_UNASSIGNED ((nrf52832_board_resource_t)-1)

typedef struct {
    nrf52832_board_resource_t spi_instance;
    nrf52832_board_resource_t pin_cs;
    nrf52832_board_resource_t pin_drdy;
    nrf52832_board_resource_t pin_reset;
    nrf52832_board_resource_t pin_pwdn;
    nrf52832_board_resource_t pin_start;
    uint32_t spi_hz;
} nrf52832_ads1299_board_config_t;

/* Conservative bring-up clock. The Nordic nRF Connect SDK (Zephyr) adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define NRF52832_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline nrf52832_ads1299_board_config_t
nrf52832_ads1299_board_config_default(void)
{
    nrf52832_ads1299_board_config_t cfg;
    cfg.spi_instance = NRF52832_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = NRF52832_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = NRF52832_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = NRF52832_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = NRF52832_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = NRF52832_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = NRF52832_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
nrf52832_ads1299_board_config_is_complete(
    const nrf52832_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != NRF52832_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != NRF52832_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != NRF52832_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != NRF52832_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != NRF52832_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != NRF52832_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
