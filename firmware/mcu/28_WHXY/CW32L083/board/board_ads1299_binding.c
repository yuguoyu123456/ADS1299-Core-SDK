#include "board_ads1299_binding.h"

#include <stddef.h>

/*
 * Weak SDK seam for the CW32L083 board binding.
 *
 * A real WHXY CW32 Standard Peripheral Library project supplies a strong definition of this
 * function (for example via board/cw32l083_cw32_spl_adapter.c) and
 * translates cfg resource identifiers to board SPI and GPIO objects.
 *
 * Until a project provides the strong adapter, cw32l083_ads1299_make_hal()
 * intentionally fails closed with CW32L083_ADS1299_BIND_ERR_SDK.
 */
#if defined(__GNUC__) || defined(__clang__)
__attribute__((weak))
#endif
int cw32l083_ads1299_sdk_make_hal(
    const cw32l083_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    (void)cfg;
    (void)out_hal;
    return CW32L083_ADS1299_BIND_ERR_SDK;
}

int cw32l083_ads1299_make_hal(
    const cw32l083_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    int rc;

    if (cfg == NULL || out_hal == NULL) {
        return CW32L083_ADS1299_BIND_ERR_ARGUMENT;
    }

    if (!cw32l083_ads1299_board_config_is_complete(cfg)) {
        return CW32L083_ADS1299_BIND_ERR_CONFIG;
    }

    /* Fail closed: callers never receive stale callbacks after a failed bind. */
    out_hal->user = NULL;
    out_hal->spi_transfer = NULL;
    out_hal->pin_write = NULL;
    out_hal->pin_read = NULL;
    out_hal->delay_us = NULL;

    rc = cw32l083_ads1299_sdk_make_hal(cfg, out_hal);
    if (rc != CW32L083_ADS1299_BIND_OK) {
        out_hal->user = NULL;
        out_hal->spi_transfer = NULL;
        out_hal->pin_write = NULL;
        out_hal->pin_read = NULL;
        out_hal->delay_us = NULL;
        return CW32L083_ADS1299_BIND_ERR_SDK;
    }

    if (out_hal->spi_transfer == NULL || out_hal->pin_write == NULL ||
        out_hal->pin_read == NULL || out_hal->delay_us == NULL) {
        out_hal->user = NULL;
        out_hal->spi_transfer = NULL;
        out_hal->pin_write = NULL;
        out_hal->pin_read = NULL;
        out_hal->delay_us = NULL;
        return CW32L083_ADS1299_BIND_ERR_SDK;
    }

    return CW32L083_ADS1299_BIND_OK;
}
