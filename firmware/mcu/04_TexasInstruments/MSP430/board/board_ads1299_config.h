#ifndef MSP430_BOARD_ADS1299_CONFIG_H
#define MSP430_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the MSP430 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the TI MSP430Ware DriverLib SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified MSP430 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and TI MSP430Ware DriverLib configuration.
 */

typedef int32_t msp430_board_resource_t;

#define MSP430_BOARD_RESOURCE_UNASSIGNED ((msp430_board_resource_t)-1)

typedef struct {
    msp430_board_resource_t spi_instance;
    msp430_board_resource_t pin_cs;
    msp430_board_resource_t pin_drdy;
    msp430_board_resource_t pin_reset;
    msp430_board_resource_t pin_pwdn;
    msp430_board_resource_t pin_start;
    uint32_t spi_hz;
} msp430_ads1299_board_config_t;

/* Conservative bring-up clock. The TI MSP430Ware DriverLib adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define MSP430_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline msp430_ads1299_board_config_t
msp430_ads1299_board_config_default(void)
{
    msp430_ads1299_board_config_t cfg;
    cfg.spi_instance = MSP430_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = MSP430_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = MSP430_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = MSP430_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = MSP430_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = MSP430_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = MSP430_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
msp430_ads1299_board_config_is_complete(
    const msp430_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != MSP430_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != MSP430_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != MSP430_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != MSP430_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != MSP430_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != MSP430_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
