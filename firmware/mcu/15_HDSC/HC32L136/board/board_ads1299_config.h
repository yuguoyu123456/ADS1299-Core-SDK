#ifndef HC32L136_BOARD_ADS1299_CONFIG_H
#define HC32L136_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the HC32L136 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the HDSC HC32 DDL SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified HC32L136 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and HDSC HC32 DDL configuration.
 */

typedef int32_t hc32l136_board_resource_t;

#define HC32L136_BOARD_RESOURCE_UNASSIGNED ((hc32l136_board_resource_t)-1)

typedef struct {
    hc32l136_board_resource_t spi_instance;
    hc32l136_board_resource_t pin_cs;
    hc32l136_board_resource_t pin_drdy;
    hc32l136_board_resource_t pin_reset;
    hc32l136_board_resource_t pin_pwdn;
    hc32l136_board_resource_t pin_start;
    uint32_t spi_hz;
} hc32l136_ads1299_board_config_t;

/* Conservative bring-up clock. The HDSC HC32 DDL adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define HC32L136_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline hc32l136_ads1299_board_config_t
hc32l136_ads1299_board_config_default(void)
{
    hc32l136_ads1299_board_config_t cfg;
    cfg.spi_instance = HC32L136_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = HC32L136_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = HC32L136_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = HC32L136_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = HC32L136_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = HC32L136_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = HC32L136_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
hc32l136_ads1299_board_config_is_complete(
    const hc32l136_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != HC32L136_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != HC32L136_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != HC32L136_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != HC32L136_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != HC32L136_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != HC32L136_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
