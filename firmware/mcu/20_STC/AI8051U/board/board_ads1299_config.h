#ifndef AI8051U_BOARD_ADS1299_CONFIG_H
#define AI8051U_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the AI8051U port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the STC32G Keil C251 / STC Library SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified AI8051U binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and STC32G Keil C251 / STC Library configuration.
 */

typedef int32_t ai8051u_board_resource_t;

#define AI8051U_BOARD_RESOURCE_UNASSIGNED ((ai8051u_board_resource_t)-1)

typedef struct {
    ai8051u_board_resource_t spi_instance;
    ai8051u_board_resource_t pin_cs;
    ai8051u_board_resource_t pin_drdy;
    ai8051u_board_resource_t pin_reset;
    ai8051u_board_resource_t pin_pwdn;
    ai8051u_board_resource_t pin_start;
    uint32_t spi_hz;
} ai8051u_ads1299_board_config_t;

/* Conservative bring-up clock. The STC32G Keil C251 / STC Library adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define AI8051U_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline ai8051u_ads1299_board_config_t
ai8051u_ads1299_board_config_default(void)
{
    ai8051u_ads1299_board_config_t cfg;
    cfg.spi_instance = AI8051U_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = AI8051U_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = AI8051U_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = AI8051U_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = AI8051U_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = AI8051U_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = AI8051U_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
ai8051u_ads1299_board_config_is_complete(
    const ai8051u_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != AI8051U_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != AI8051U_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != AI8051U_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != AI8051U_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != AI8051U_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != AI8051U_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
