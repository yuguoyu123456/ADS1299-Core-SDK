#ifndef AVR128DA48_BOARD_ADS1299_CONFIG_H
#define AVR128DA48_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the AVR128DA48 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Microchip AVR-Libc / MCC Melody SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified AVR128DA48 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Microchip AVR-Libc / MCC Melody configuration.
 */

typedef int32_t avr128da48_board_resource_t;

#define AVR128DA48_BOARD_RESOURCE_UNASSIGNED ((avr128da48_board_resource_t)-1)

typedef struct {
    avr128da48_board_resource_t spi_instance;
    avr128da48_board_resource_t pin_cs;
    avr128da48_board_resource_t pin_drdy;
    avr128da48_board_resource_t pin_reset;
    avr128da48_board_resource_t pin_pwdn;
    avr128da48_board_resource_t pin_start;
    uint32_t spi_hz;
} avr128da48_ads1299_board_config_t;

/* Conservative bring-up clock. The Microchip AVR-Libc / MCC Melody adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define AVR128DA48_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline avr128da48_ads1299_board_config_t
avr128da48_ads1299_board_config_default(void)
{
    avr128da48_ads1299_board_config_t cfg;
    cfg.spi_instance = AVR128DA48_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = AVR128DA48_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = AVR128DA48_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = AVR128DA48_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = AVR128DA48_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = AVR128DA48_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = AVR128DA48_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
avr128da48_ads1299_board_config_is_complete(
    const avr128da48_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != AVR128DA48_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != AVR128DA48_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != AVR128DA48_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != AVR128DA48_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != AVR128DA48_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != AVR128DA48_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
