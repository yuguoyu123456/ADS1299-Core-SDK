#ifndef SAML21_BOARD_ADS1299_CONFIG_H
#define SAML21_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the SAML21 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Microchip MPLAB Harmony v3 SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified SAML21 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Microchip MPLAB Harmony v3 configuration.
 */

typedef int32_t saml21_board_resource_t;

#define SAML21_BOARD_RESOURCE_UNASSIGNED ((saml21_board_resource_t)-1)

typedef struct {
    saml21_board_resource_t spi_instance;
    saml21_board_resource_t pin_cs;
    saml21_board_resource_t pin_drdy;
    saml21_board_resource_t pin_reset;
    saml21_board_resource_t pin_pwdn;
    saml21_board_resource_t pin_start;
    uint32_t spi_hz;
} saml21_ads1299_board_config_t;

/* Conservative bring-up clock. The Microchip MPLAB Harmony v3 adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define SAML21_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline saml21_ads1299_board_config_t
saml21_ads1299_board_config_default(void)
{
    saml21_ads1299_board_config_t cfg;
    cfg.spi_instance = SAML21_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = SAML21_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = SAML21_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = SAML21_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = SAML21_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = SAML21_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = SAML21_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
saml21_ads1299_board_config_is_complete(
    const saml21_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != SAML21_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != SAML21_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != SAML21_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != SAML21_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != SAML21_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != SAML21_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
