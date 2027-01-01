#ifndef AT32F403A_BOARD_ADS1299_CONFIG_H
#define AT32F403A_BOARD_ADS1299_CONFIG_H

#include <stdint.h>

/*
 * Single hardware-dependent configuration point for the AT32F403A port.
 *
 * These fields describe board resources rather than ADS1299 register policy.
 * Bind them to the Artery AT32 Firmware Library SPI and GPIO identifiers generated or
 * assigned for the exact target board. Keep all ADS1299 register and frame
 * protocol logic in firmware/core_driver/ads1299.
 *
 * TEMPLATE STATUS: the repository does not yet claim a build-verified or
 * board-verified AT32F403A binding. Replace the *_UNASSIGNED values only after
 * checking the exact board schematic and Artery AT32 Firmware Library configuration.
 */

typedef int32_t at32f403a_board_resource_t;

#define AT32F403A_BOARD_RESOURCE_UNASSIGNED ((at32f403a_board_resource_t)-1)

typedef struct {
    at32f403a_board_resource_t spi_instance;
    at32f403a_board_resource_t pin_cs;
    at32f403a_board_resource_t pin_drdy;
    at32f403a_board_resource_t pin_reset;
    at32f403a_board_resource_t pin_pwdn;
    at32f403a_board_resource_t pin_start;
    uint32_t spi_hz;
} at32f403a_ads1299_board_config_t;

/* Conservative bring-up clock. The Artery AT32 Firmware Library adapter must configure
 * SPI Mode 1 (CPOL=0, CPHA=1), 8-bit, MSB-first with software-controlled CS. */
#define AT32F403A_ADS1299_DEFAULT_SPI_HZ 1000000u

static inline at32f403a_ads1299_board_config_t
at32f403a_ads1299_board_config_default(void)
{
    at32f403a_ads1299_board_config_t cfg;
    cfg.spi_instance = AT32F403A_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_cs = AT32F403A_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_drdy = AT32F403A_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_reset = AT32F403A_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_pwdn = AT32F403A_BOARD_RESOURCE_UNASSIGNED;
    cfg.pin_start = AT32F403A_BOARD_RESOURCE_UNASSIGNED;
    cfg.spi_hz = AT32F403A_ADS1299_DEFAULT_SPI_HZ;
    return cfg;
}

static inline int
at32f403a_ads1299_board_config_is_complete(
    const at32f403a_ads1299_board_config_t *cfg)
{
    return cfg != 0 &&
           cfg->spi_instance != AT32F403A_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_cs != AT32F403A_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_drdy != AT32F403A_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_reset != AT32F403A_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_pwdn != AT32F403A_BOARD_RESOURCE_UNASSIGNED &&
           cfg->pin_start != AT32F403A_BOARD_RESOURCE_UNASSIGNED &&
           cfg->spi_hz > 0u && cfg->spi_hz <= 4000000u;
}

#endif
