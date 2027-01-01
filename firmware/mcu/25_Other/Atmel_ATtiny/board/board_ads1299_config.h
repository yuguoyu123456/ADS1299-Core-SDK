#ifndef ATMEL_ATTINY_BOARD_ADS1299_CONFIG_H
#define ATMEL_ATTINY_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the Atmel_ATtiny port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the avr-libc / Microchip AVR Device Pack SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified Atmel_ATtiny binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and avr-libc / Microchip AVR Device Pack configuration.
 */

typedef int32_t atmel_attiny_board_resource_t;

#define ATMEL_ATTINY_BOARD_RESOURCE_UNASSIGNED ((atmel_attiny_board_resource_t)-1)

typedef struct {
    atmel_attiny_board_resource_t spi_instance;
    atmel_attiny_board_resource_t pin_cs;
    atmel_attiny_board_resource_t pin_drdy;
    atmel_attiny_board_resource_t pin_reset;
    atmel_attiny_board_resource_t pin_pwdn;
    atmel_attiny_board_resource_t pin_start;
    uint32_t spi_hz;
} atmel_attiny_ads1299_board_config_t;

/* Conservative bring-up clock. The avr-libc / Microchip AVR Device Pack adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define ATMEL_ATTINY_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline atmel_attiny_ads1299_board_config_t
atmel_attiny_ads1299_board_config_default(void)
{
    atmel_attiny_ads1299_board_config_t cfg;
    cfg.spi_instance = ATMEL_ATTINY_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = ATMEL_ATTINY_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = ATMEL_ATTINY_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = ATMEL_ATTINY_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = ATMEL_ATTINY_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = ATMEL_ATTINY_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = ATMEL_ATTINY_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
atmel_attiny_ads1299_board_config_is_complete(
    const atmel_attiny_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != ATMEL_ATTINY_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != ATMEL_ATTINY_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != ATMEL_ATTINY_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != ATMEL_ATTINY_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != ATMEL_ATTINY_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != ATMEL_ATTINY_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
