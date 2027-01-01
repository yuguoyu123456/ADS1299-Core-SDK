#include "board_ads1299_binding.h"

#include <stddef.h>

/*
 * Weak SDK seam for the RL78 board binding.
 *
 * A real Renesas RL78 Smart Configurator project supplies a strong definition of this
 * function (for example via board/rl78_rl78_sc_adapter.c) and
 * translates cfg resource identifiers to board SPI and GPIO objects.
 *
 * Until a project provides the strong adapter, rl78_ads1299_make_hal()
 * intentionally fails closed with RL78_ADS1299_BIND_ERR_SDK.
 */
#if defined(__GNUC__) || defined(__clang__)
__attribute__((weak))
#endif
int rl78_ads1299_sdk_make_hal(
    const rl78_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    (void)cfg;
    (void)out_hal;
    return RL78_ADS1299_BIND_ERR_SDK;
}

int rl78_ads1299_make_hal(
    const rl78_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    int rc;

    if (cfg == NULL || out_hal == NULL) {
        return RL78_ADS1299_BIND_ERR_ARGUMENT;
    }

    if (!rl78_ads1299_board_config_is_complete(cfg)) {
        return RL78_ADS1299_BIND_ERR_CONFIG;
    }

    /* Fail closed: callers never receive stale callbacks after a failed bind. */
    out_hal->user = NULL;
    out_hal->spi_transfer = NULL;
    out_hal->pin_write = NULL;
    out_hal->pin_read = NULL;
    out_hal->delay_us = NULL;

    rc = rl78_ads1299_sdk_make_hal(cfg, out_hal);
    if (rc != RL78_ADS1299_BIND_OK) {
        out_hal->user = NULL;
        out_hal->spi_transfer = NULL;
        out_hal->pin_write = NULL;
        out_hal->pin_read = NULL;
        out_hal->delay_us = NULL;
        return RL78_ADS1299_BIND_ERR_SDK;
    }

    if (out_hal->spi_transfer == NULL || out_hal->pin_write == NULL ||
        out_hal->pin_read == NULL || out_hal->delay_us == NULL) {
        out_hal->user = NULL;
        out_hal->spi_transfer = NULL;
        out_hal->pin_write = NULL;
        out_hal->pin_read = NULL;
        out_hal->delay_us = NULL;
        return RL78_ADS1299_BIND_ERR_SDK;
    }

    return RL78_ADS1299_BIND_OK;
}
