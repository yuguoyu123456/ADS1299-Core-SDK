#ifndef STC32G12K128_BOARD_ADS1299_CONFIG_H
#define STC32G12K128_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the STC32G12K128 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the STC32G Keil C251 / STC Library SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified STC32G12K128 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and STC32G Keil C251 / STC Library configuration.
 */

typedef int32_t stc32g12k128_board_resource_t;

#define STC32G12K128_BOARD_RESOURCE_UNASSIGNED ((stc32g12k128_board_resource_t)-1)

typedef struct {
    stc32g12k128_board_resource_t spi_instance;
    stc32g12k128_board_resource_t pin_cs;
    stc32g12k128_board_resource_t pin_drdy;
    stc32g12k128_board_resource_t pin_reset;
    stc32g12k128_board_resource_t pin_pwdn;
    stc32g12k128_board_resource_t pin_start;
    uint32_t spi_hz;
} stc32g12k128_ads1299_board_config_t;

/* Conservative bring-up clock. The STC32G Keil C251 / STC Library adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define STC32G12K128_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline stc32g12k128_ads1299_board_config_t
stc32g12k128_ads1299_board_config_default(void)
{
    stc32g12k128_ads1299_board_config_t cfg;
    cfg.spi_instance = STC32G12K128_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = STC32G12K128_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = STC32G12K128_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = STC32G12K128_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = STC32G12K128_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = STC32G12K128_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = STC32G12K128_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
stc32g12k128_ads1299_board_config_is_complete(
    const stc32g12k128_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != STC32G12K128_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != STC32G12K128_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != STC32G12K128_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != STC32G12K128_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != STC32G12K128_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != STC32G12K128_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
