#ifndef AMLOGIC_IOT_BOARD_ADS1299_CONFIG_H
#define AMLOGIC_IOT_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the Amlogic_IoT port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Amlogic_IoT Vendor BSP / HAL SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified Amlogic_IoT binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Amlogic_IoT Vendor BSP / HAL configuration.
 */

typedef int32_t amlogic_iot_board_resource_t;

#define AMLOGIC_IOT_BOARD_RESOURCE_UNASSIGNED ((amlogic_iot_board_resource_t)-1)

typedef struct {
    amlogic_iot_board_resource_t spi_instance;
    amlogic_iot_board_resource_t pin_cs;
    amlogic_iot_board_resource_t pin_drdy;
    amlogic_iot_board_resource_t pin_reset;
    amlogic_iot_board_resource_t pin_pwdn;
    amlogic_iot_board_resource_t pin_start;
    uint32_t spi_hz;
} amlogic_iot_ads1299_board_config_t;

/* Conservative bring-up clock. The Amlogic_IoT Vendor BSP / HAL adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define AMLOGIC_IOT_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline amlogic_iot_ads1299_board_config_t
amlogic_iot_ads1299_board_config_default(void)
{
    amlogic_iot_ads1299_board_config_t cfg;
    cfg.spi_instance = AMLOGIC_IOT_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = AMLOGIC_IOT_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = AMLOGIC_IOT_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = AMLOGIC_IOT_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = AMLOGIC_IOT_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = AMLOGIC_IOT_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = AMLOGIC_IOT_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
amlogic_iot_ads1299_board_config_is_complete(
    const amlogic_iot_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != AMLOGIC_IOT_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != AMLOGIC_IOT_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != AMLOGIC_IOT_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != AMLOGIC_IOT_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != AMLOGIC_IOT_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != AMLOGIC_IOT_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
