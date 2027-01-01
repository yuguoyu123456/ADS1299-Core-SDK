#include "board_ads1299_binding.h"

#include <stddef.h>

/*
 * Weak SDK seam for the BL602 board binding.
 *
 * A real Bouffalo SDK project supplies a strong definition of this
 * function (for example via board/bl602_bouffalo_sdk_adapter.c) and
 * translates cfg resource identifiers to board SPI and GPIO objects.
 *
 * Until a project provides the strong adapter, bl602_ads1299_make_hal()
 * intentionally fails closed with BL602_ADS1299_BIND_ERR_SDK.
 */
#if defined(__GNUC__) || defined(__clang__)
__attribute__((weak))
#endif
int bl602_ads1299_sdk_make_hal(
    const bl602_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    (void)cfg;
    (void)out_hal;
    return BL602_ADS1299_BIND_ERR_SDK;
}

int bl602_ads1299_make_hal(
    const bl602_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    int rc;

    if (cfg == NULL || out_hal == NULL) {
        return BL602_ADS1299_BIND_ERR_ARGUMENT;
    }

    if (!bl602_ads1299_board_config_is_complete(cfg)) {
        return BL602_ADS1299_BIND_ERR_CONFIG;
    }

    /* Fail closed: callers never receive stale callbacks after a failed bind. */
    out_hal->user = NULL;
    out_hal->spi_transfer = NULL;
    out_hal->pin_write = NULL;
    out_hal->pin_read = NULL;
    out_hal->delay_us = NULL;

    rc = bl602_ads1299_sdk_make_hal(cfg, out_hal);
    if (rc != BL602_ADS1299_BIND_OK) {
        out_hal->user = NULL;
        out_hal->spi_transfer = NULL;
        out_hal->pin_write = NULL;
        out_hal->pin_read = NULL;
        out_hal->delay_us = NULL;
        return BL602_ADS1299_BIND_ERR_SDK;
    }

    if (out_hal->spi_transfer == NULL || out_hal->pin_write == NULL ||
        out_hal->pin_read == NULL || out_hal->delay_us == NULL) {
        out_hal->user = NULL;
        out_hal->spi_transfer = NULL;
        out_hal->pin_write = NULL;
        out_hal->pin_read = NULL;
        out_hal->delay_us = NULL;
        return BL602_ADS1299_BIND_ERR_SDK;
    }

    return BL602_ADS1299_BIND_OK;
}
