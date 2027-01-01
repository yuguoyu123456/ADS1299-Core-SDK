#ifndef PIC32CZ_CA80_BOARD_ADS1299_CONFIG_H
#define PIC32CZ_CA80_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the PIC32CZ_CA80 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Microchip MPLAB Harmony v3 SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified PIC32CZ_CA80 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Microchip MPLAB Harmony v3 configuration.
 */

typedef int32_t pic32cz_ca80_board_resource_t;

#define PIC32CZ_CA80_BOARD_RESOURCE_UNASSIGNED ((pic32cz_ca80_board_resource_t)-1)

typedef struct {
    pic32cz_ca80_board_resource_t spi_instance;
    pic32cz_ca80_board_resource_t pin_cs;
    pic32cz_ca80_board_resource_t pin_drdy;
    pic32cz_ca80_board_resource_t pin_reset;
    pic32cz_ca80_board_resource_t pin_pwdn;
    pic32cz_ca80_board_resource_t pin_start;
    uint32_t spi_hz;
} pic32cz_ca80_ads1299_board_config_t;

/* Conservative bring-up clock. The Microchip MPLAB Harmony v3 adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define PIC32CZ_CA80_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline pic32cz_ca80_ads1299_board_config_t
pic32cz_ca80_ads1299_board_config_default(void)
{
    pic32cz_ca80_ads1299_board_config_t cfg;
    cfg.spi_instance = PIC32CZ_CA80_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = PIC32CZ_CA80_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = PIC32CZ_CA80_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = PIC32CZ_CA80_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = PIC32CZ_CA80_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = PIC32CZ_CA80_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = PIC32CZ_CA80_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
pic32cz_ca80_ads1299_board_config_is_complete(
    const pic32cz_ca80_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != PIC32CZ_CA80_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != PIC32CZ_CA80_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != PIC32CZ_CA80_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != PIC32CZ_CA80_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != PIC32CZ_CA80_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != PIC32CZ_CA80_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
