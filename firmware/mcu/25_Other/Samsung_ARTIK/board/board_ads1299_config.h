#ifndef SAMSUNG_ARTIK_BOARD_ADS1299_CONFIG_H
#define SAMSUNG_ARTIK_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the Samsung_ARTIK port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Samsung_ARTIK Vendor BSP / HAL SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified Samsung_ARTIK binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Samsung_ARTIK Vendor BSP / HAL configuration.
 */

typedef int32_t samsung_artik_board_resource_t;

#define SAMSUNG_ARTIK_BOARD_RESOURCE_UNASSIGNED ((samsung_artik_board_resource_t)-1)

typedef struct {
    samsung_artik_board_resource_t spi_instance;
    samsung_artik_board_resource_t pin_cs;
    samsung_artik_board_resource_t pin_drdy;
    samsung_artik_board_resource_t pin_reset;
    samsung_artik_board_resource_t pin_pwdn;
    samsung_artik_board_resource_t pin_start;
    uint32_t spi_hz;
} samsung_artik_ads1299_board_config_t;

/* Conservative bring-up clock. The Samsung_ARTIK Vendor BSP / HAL adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define SAMSUNG_ARTIK_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline samsung_artik_ads1299_board_config_t
samsung_artik_ads1299_board_config_default(void)
{
    samsung_artik_ads1299_board_config_t cfg;
    cfg.spi_instance = SAMSUNG_ARTIK_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = SAMSUNG_ARTIK_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = SAMSUNG_ARTIK_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = SAMSUNG_ARTIK_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = SAMSUNG_ARTIK_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = SAMSUNG_ARTIK_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = SAMSUNG_ARTIK_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
samsung_artik_ads1299_board_config_is_complete(
    const samsung_artik_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != SAMSUNG_ARTIK_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != SAMSUNG_ARTIK_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != SAMSUNG_ARTIK_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != SAMSUNG_ARTIK_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != SAMSUNG_ARTIK_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != SAMSUNG_ARTIK_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
