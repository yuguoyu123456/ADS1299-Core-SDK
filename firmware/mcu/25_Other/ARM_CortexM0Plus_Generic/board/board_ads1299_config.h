#ifndef ARM_CORTEXM0PLUS_GENERIC_BOARD_ADS1299_CONFIG_H
#define ARM_CORTEXM0PLUS_GENERIC_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the ARM_CortexM0Plus_Generic port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the ARM CMSIS-Driver SPI SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified ARM_CortexM0Plus_Generic binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and ARM CMSIS-Driver SPI configuration.
 */

typedef int32_t arm_cortexm0plus_generic_board_resource_t;

#define ARM_CORTEXM0PLUS_GENERIC_BOARD_RESOURCE_UNASSIGNED ((arm_cortexm0plus_generic_board_resource_t)-1)

typedef struct {
    arm_cortexm0plus_generic_board_resource_t spi_instance;
    arm_cortexm0plus_generic_board_resource_t pin_cs;
    arm_cortexm0plus_generic_board_resource_t pin_drdy;
    arm_cortexm0plus_generic_board_resource_t pin_reset;
    arm_cortexm0plus_generic_board_resource_t pin_pwdn;
    arm_cortexm0plus_generic_board_resource_t pin_start;
    uint32_t spi_hz;
} arm_cortexm0plus_generic_ads1299_board_config_t;

/* Conservative bring-up clock. The ARM CMSIS-Driver SPI adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define ARM_CORTEXM0PLUS_GENERIC_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline arm_cortexm0plus_generic_ads1299_board_config_t
arm_cortexm0plus_generic_ads1299_board_config_default(void)
{
    arm_cortexm0plus_generic_ads1299_board_config_t cfg;
    cfg.spi_instance = ARM_CORTEXM0PLUS_GENERIC_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = ARM_CORTEXM0PLUS_GENERIC_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = ARM_CORTEXM0PLUS_GENERIC_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = ARM_CORTEXM0PLUS_GENERIC_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = ARM_CORTEXM0PLUS_GENERIC_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = ARM_CORTEXM0PLUS_GENERIC_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = ARM_CORTEXM0PLUS_GENERIC_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
arm_cortexm0plus_generic_ads1299_board_config_is_complete(
    const arm_cortexm0plus_generic_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != ARM_CORTEXM0PLUS_GENERIC_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != ARM_CORTEXM0PLUS_GENERIC_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != ARM_CORTEXM0PLUS_GENERIC_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != ARM_CORTEXM0PLUS_GENERIC_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != ARM_CORTEXM0PLUS_GENERIC_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != ARM_CORTEXM0PLUS_GENERIC_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
