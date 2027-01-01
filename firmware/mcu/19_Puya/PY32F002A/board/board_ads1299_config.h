#ifndef PY32F002A_BOARD_ADS1299_CONFIG_H
#define PY32F002A_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the PY32F002A port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Puya PY32 HAL SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified PY32F002A binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Puya PY32 HAL configuration.
 */

typedef int32_t py32f002a_board_resource_t;

#define PY32F002A_BOARD_RESOURCE_UNASSIGNED ((py32f002a_board_resource_t)-1)

typedef struct {
    py32f002a_board_resource_t spi_instance;
    py32f002a_board_resource_t pin_cs;
    py32f002a_board_resource_t pin_drdy;
    py32f002a_board_resource_t pin_reset;
    py32f002a_board_resource_t pin_pwdn;
    py32f002a_board_resource_t pin_start;
    uint32_t spi_hz;
} py32f002a_ads1299_board_config_t;

/* Conservative bring-up clock. The Puya PY32 HAL adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define PY32F002A_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline py32f002a_ads1299_board_config_t
py32f002a_ads1299_board_config_default(void)
{
    py32f002a_ads1299_board_config_t cfg;
    cfg.spi_instance = PY32F002A_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = PY32F002A_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = PY32F002A_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = PY32F002A_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = PY32F002A_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = PY32F002A_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = PY32F002A_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
py32f002a_ads1299_board_config_is_complete(
    const py32f002a_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != PY32F002A_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != PY32F002A_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != PY32F002A_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != PY32F002A_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != PY32F002A_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != PY32F002A_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
