#ifndef M55M1_BOARD_ADS1299_CONFIG_H
#define M55M1_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the M55M1 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Nuvoton NuMicro BSP SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified M55M1 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Nuvoton NuMicro BSP configuration.
 */

typedef int32_t m55m1_board_resource_t;

#define M55M1_BOARD_RESOURCE_UNASSIGNED ((m55m1_board_resource_t)-1)

typedef struct {
    m55m1_board_resource_t spi_instance;
    m55m1_board_resource_t pin_cs;
    m55m1_board_resource_t pin_drdy;
    m55m1_board_resource_t pin_reset;
    m55m1_board_resource_t pin_pwdn;
    m55m1_board_resource_t pin_start;
    uint32_t spi_hz;
} m55m1_ads1299_board_config_t;

/* Conservative bring-up clock. The Nuvoton NuMicro BSP adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define M55M1_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline m55m1_ads1299_board_config_t
m55m1_ads1299_board_config_default(void)
{
    m55m1_ads1299_board_config_t cfg;
    cfg.spi_instance = M55M1_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = M55M1_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = M55M1_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = M55M1_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = M55M1_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = M55M1_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = M55M1_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
m55m1_ads1299_board_config_is_complete(
    const m55m1_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != M55M1_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != M55M1_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != M55M1_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != M55M1_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != M55M1_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != M55M1_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
