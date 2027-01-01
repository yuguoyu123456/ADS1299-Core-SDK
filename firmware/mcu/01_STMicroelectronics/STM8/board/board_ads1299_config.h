#ifndef STM8_BOARD_ADS1299_CONFIG_H
#define STM8_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the STM8 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the STM8 Standard Peripheral Library SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified STM8 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and STM8 Standard Peripheral Library configuration.
 */

typedef int32_t stm8_board_resource_t;

#define STM8_BOARD_RESOURCE_UNASSIGNED ((stm8_board_resource_t)-1)

typedef struct {
    stm8_board_resource_t spi_instance;
    stm8_board_resource_t pin_cs;
    stm8_board_resource_t pin_drdy;
    stm8_board_resource_t pin_reset;
    stm8_board_resource_t pin_pwdn;
    stm8_board_resource_t pin_start;
    uint32_t spi_hz;
} stm8_ads1299_board_config_t;

/* Conservative bring-up clock. The STM8 Standard Peripheral Library adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define STM8_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline stm8_ads1299_board_config_t
stm8_ads1299_board_config_default(void)
{
    stm8_ads1299_board_config_t cfg;
    cfg.spi_instance = STM8_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = STM8_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = STM8_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = STM8_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = STM8_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = STM8_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = STM8_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
stm8_ads1299_board_config_is_complete(
    const stm8_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != STM8_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != STM8_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != STM8_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != STM8_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != STM8_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != STM8_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
