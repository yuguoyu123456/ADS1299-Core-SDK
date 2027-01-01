#ifndef DSP_ADI_SHARC_BOARD_ADS1299_CONFIG_H
#define DSP_ADI_SHARC_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the DSP_ADI_SHARC port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the DSP_ADI_SHARC Vendor BSP / HAL SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified DSP_ADI_SHARC binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and DSP_ADI_SHARC Vendor BSP / HAL configuration.
 */

typedef int32_t dsp_adi_sharc_board_resource_t;

#define DSP_ADI_SHARC_BOARD_RESOURCE_UNASSIGNED ((dsp_adi_sharc_board_resource_t)-1)

typedef struct {
    dsp_adi_sharc_board_resource_t spi_instance;
    dsp_adi_sharc_board_resource_t pin_cs;
    dsp_adi_sharc_board_resource_t pin_drdy;
    dsp_adi_sharc_board_resource_t pin_reset;
    dsp_adi_sharc_board_resource_t pin_pwdn;
    dsp_adi_sharc_board_resource_t pin_start;
    uint32_t spi_hz;
} dsp_adi_sharc_ads1299_board_config_t;

/* Conservative bring-up clock. The DSP_ADI_SHARC Vendor BSP / HAL adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define DSP_ADI_SHARC_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline dsp_adi_sharc_ads1299_board_config_t
dsp_adi_sharc_ads1299_board_config_default(void)
{
    dsp_adi_sharc_ads1299_board_config_t cfg;
    cfg.spi_instance = DSP_ADI_SHARC_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = DSP_ADI_SHARC_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = DSP_ADI_SHARC_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = DSP_ADI_SHARC_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = DSP_ADI_SHARC_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = DSP_ADI_SHARC_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = DSP_ADI_SHARC_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
dsp_adi_sharc_ads1299_board_config_is_complete(
    const dsp_adi_sharc_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != DSP_ADI_SHARC_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != DSP_ADI_SHARC_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != DSP_ADI_SHARC_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != DSP_ADI_SHARC_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != DSP_ADI_SHARC_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != DSP_ADI_SHARC_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
