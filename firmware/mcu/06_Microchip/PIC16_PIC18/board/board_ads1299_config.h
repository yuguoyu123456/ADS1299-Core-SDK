#ifndef PIC16_PIC18_BOARD_ADS1299_CONFIG_H
#define PIC16_PIC18_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the PIC16_PIC18 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Microchip MPLAB XC8 / MCC SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified PIC16_PIC18 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Microchip MPLAB XC8 / MCC configuration.
 */

typedef int32_t pic16_pic18_board_resource_t;

#define PIC16_PIC18_BOARD_RESOURCE_UNASSIGNED ((pic16_pic18_board_resource_t)-1)

typedef struct {
    pic16_pic18_board_resource_t spi_instance;
    pic16_pic18_board_resource_t pin_cs;
    pic16_pic18_board_resource_t pin_drdy;
    pic16_pic18_board_resource_t pin_reset;
    pic16_pic18_board_resource_t pin_pwdn;
    pic16_pic18_board_resource_t pin_start;
    uint32_t spi_hz;
} pic16_pic18_ads1299_board_config_t;

/* Conservative bring-up clock. The Microchip MPLAB XC8 / MCC adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define PIC16_PIC18_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline pic16_pic18_ads1299_board_config_t
pic16_pic18_ads1299_board_config_default(void)
{
    pic16_pic18_ads1299_board_config_t cfg;
    cfg.spi_instance = PIC16_PIC18_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = PIC16_PIC18_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = PIC16_PIC18_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = PIC16_PIC18_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = PIC16_PIC18_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = PIC16_PIC18_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = PIC16_PIC18_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
pic16_pic18_ads1299_board_config_is_complete(
    const pic16_pic18_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != PIC16_PIC18_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != PIC16_PIC18_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != PIC16_PIC18_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != PIC16_PIC18_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != PIC16_PIC18_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != PIC16_PIC18_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
