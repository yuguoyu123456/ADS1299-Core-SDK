#ifndef TM4C123GH6PM_BOARD_ADS1299_CONFIG_H
#define TM4C123GH6PM_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the TM4C123GH6PM port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the TI TivaWare Peripheral Driver Library SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified TM4C123GH6PM binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and TI TivaWare Peripheral Driver Library configuration.
 */

typedef int32_t tm4c123gh6pm_board_resource_t;

#define TM4C123GH6PM_BOARD_RESOURCE_UNASSIGNED ((tm4c123gh6pm_board_resource_t)-1)

typedef struct {
    tm4c123gh6pm_board_resource_t spi_instance;
    tm4c123gh6pm_board_resource_t pin_cs;
    tm4c123gh6pm_board_resource_t pin_drdy;
    tm4c123gh6pm_board_resource_t pin_reset;
    tm4c123gh6pm_board_resource_t pin_pwdn;
    tm4c123gh6pm_board_resource_t pin_start;
    uint32_t spi_hz;
} tm4c123gh6pm_ads1299_board_config_t;

/* Conservative bring-up clock. The TI TivaWare Peripheral Driver Library adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define TM4C123GH6PM_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline tm4c123gh6pm_ads1299_board_config_t
tm4c123gh6pm_ads1299_board_config_default(void)
{
    tm4c123gh6pm_ads1299_board_config_t cfg;
    cfg.spi_instance = TM4C123GH6PM_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = TM4C123GH6PM_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = TM4C123GH6PM_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = TM4C123GH6PM_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = TM4C123GH6PM_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = TM4C123GH6PM_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = TM4C123GH6PM_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
tm4c123gh6pm_ads1299_board_config_is_complete(
    const tm4c123gh6pm_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != TM4C123GH6PM_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != TM4C123GH6PM_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != TM4C123GH6PM_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != TM4C123GH6PM_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != TM4C123GH6PM_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != TM4C123GH6PM_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
