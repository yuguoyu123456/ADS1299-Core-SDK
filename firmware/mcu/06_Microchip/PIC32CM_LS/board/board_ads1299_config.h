#ifndef PIC32CM_LS_BOARD_ADS1299_CONFIG_H
#define PIC32CM_LS_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the PIC32CM_LS port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Microchip MPLAB Harmony v3 SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified PIC32CM_LS binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Microchip MPLAB Harmony v3 configuration.
 */

typedef int32_t pic32cm_ls_board_resource_t;

#define PIC32CM_LS_BOARD_RESOURCE_UNASSIGNED ((pic32cm_ls_board_resource_t)-1)

typedef struct {
    pic32cm_ls_board_resource_t spi_instance;
    pic32cm_ls_board_resource_t pin_cs;
    pic32cm_ls_board_resource_t pin_drdy;
    pic32cm_ls_board_resource_t pin_reset;
    pic32cm_ls_board_resource_t pin_pwdn;
    pic32cm_ls_board_resource_t pin_start;
    uint32_t spi_hz;
} pic32cm_ls_ads1299_board_config_t;

/* Conservative bring-up clock. The Microchip MPLAB Harmony v3 adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define PIC32CM_LS_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline pic32cm_ls_ads1299_board_config_t
pic32cm_ls_ads1299_board_config_default(void)
{
    pic32cm_ls_ads1299_board_config_t cfg;
    cfg.spi_instance = PIC32CM_LS_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = PIC32CM_LS_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = PIC32CM_LS_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = PIC32CM_LS_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = PIC32CM_LS_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = PIC32CM_LS_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = PIC32CM_LS_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
pic32cm_ls_ads1299_board_config_is_complete(
    const pic32cm_ls_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != PIC32CM_LS_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != PIC32CM_LS_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != PIC32CM_LS_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != PIC32CM_LS_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != PIC32CM_LS_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != PIC32CM_LS_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
