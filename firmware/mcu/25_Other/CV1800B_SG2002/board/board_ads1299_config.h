#ifndef CV1800B_SG2002_BOARD_ADS1299_CONFIG_H
#define CV1800B_SG2002_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the CV1800B_SG2002 port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the CV1800B_SG2002 Vendor BSP / HAL SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified CV1800B_SG2002 binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and CV1800B_SG2002 Vendor BSP / HAL configuration.
 */

typedef int32_t cv1800b_sg2002_board_resource_t;

#define CV1800B_SG2002_BOARD_RESOURCE_UNASSIGNED ((cv1800b_sg2002_board_resource_t)-1)

typedef struct {
    cv1800b_sg2002_board_resource_t spi_instance;
    cv1800b_sg2002_board_resource_t pin_cs;
    cv1800b_sg2002_board_resource_t pin_drdy;
    cv1800b_sg2002_board_resource_t pin_reset;
    cv1800b_sg2002_board_resource_t pin_pwdn;
    cv1800b_sg2002_board_resource_t pin_start;
    uint32_t spi_hz;
} cv1800b_sg2002_ads1299_board_config_t;

/* Conservative bring-up clock. The CV1800B_SG2002 Vendor BSP / HAL adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define CV1800B_SG2002_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline cv1800b_sg2002_ads1299_board_config_t
cv1800b_sg2002_ads1299_board_config_default(void)
{
    cv1800b_sg2002_ads1299_board_config_t cfg;
    cfg.spi_instance = CV1800B_SG2002_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = CV1800B_SG2002_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = CV1800B_SG2002_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = CV1800B_SG2002_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = CV1800B_SG2002_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = CV1800B_SG2002_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = CV1800B_SG2002_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
cv1800b_sg2002_ads1299_board_config_is_complete(
    const cv1800b_sg2002_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != CV1800B_SG2002_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != CV1800B_SG2002_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != CV1800B_SG2002_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != CV1800B_SG2002_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != CV1800B_SG2002_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != CV1800B_SG2002_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
