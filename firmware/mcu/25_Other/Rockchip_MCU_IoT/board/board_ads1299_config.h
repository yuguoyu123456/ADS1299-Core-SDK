#ifndef ROCKCHIP_MCU_IOT_BOARD_ADS1299_CONFIG_H
#define ROCKCHIP_MCU_IOT_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the Rockchip_MCU_IoT port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Rockchip_MCU_IoT Vendor BSP / HAL SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified Rockchip_MCU_IoT binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Rockchip_MCU_IoT Vendor BSP / HAL configuration.
 */

typedef int32_t rockchip_mcu_iot_board_resource_t;

#define ROCKCHIP_MCU_IOT_BOARD_RESOURCE_UNASSIGNED ((rockchip_mcu_iot_board_resource_t)-1)

typedef struct {
    rockchip_mcu_iot_board_resource_t spi_instance;
    rockchip_mcu_iot_board_resource_t pin_cs;
    rockchip_mcu_iot_board_resource_t pin_drdy;
    rockchip_mcu_iot_board_resource_t pin_reset;
    rockchip_mcu_iot_board_resource_t pin_pwdn;
    rockchip_mcu_iot_board_resource_t pin_start;
    uint32_t spi_hz;
} rockchip_mcu_iot_ads1299_board_config_t;

/* Conservative bring-up clock. The Rockchip_MCU_IoT Vendor BSP / HAL adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define ROCKCHIP_MCU_IOT_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline rockchip_mcu_iot_ads1299_board_config_t
rockchip_mcu_iot_ads1299_board_config_default(void)
{
    rockchip_mcu_iot_ads1299_board_config_t cfg;
    cfg.spi_instance = ROCKCHIP_MCU_IOT_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = ROCKCHIP_MCU_IOT_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = ROCKCHIP_MCU_IOT_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = ROCKCHIP_MCU_IOT_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = ROCKCHIP_MCU_IOT_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = ROCKCHIP_MCU_IOT_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = ROCKCHIP_MCU_IOT_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
rockchip_mcu_iot_ads1299_board_config_is_complete(
    const rockchip_mcu_iot_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != ROCKCHIP_MCU_IOT_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != ROCKCHIP_MCU_IOT_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != ROCKCHIP_MCU_IOT_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != ROCKCHIP_MCU_IOT_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != ROCKCHIP_MCU_IOT_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != ROCKCHIP_MCU_IOT_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
