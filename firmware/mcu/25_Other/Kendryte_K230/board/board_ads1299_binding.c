#include "board_ads1299_binding.h"

#include <stddef.h>

/*
 * Weak SDK seam for the Kendryte_K230 board binding.
 *
 * A real Kendryte_K230 Vendor BSP / HAL project supplies a strong definition of this
 * function (for example via board/kendryte_k230_vendor_bsp_adapter.c) and
 * translates cfg resource identifiers to board SPI and GPIO objects.
 *
 * Until a project provides the strong adapter, kendryte_k230_ads1299_make_hal()
 * intentionally fails closed with KENDRYTE_K230_ADS1299_BIND_ERR_SDK.
 */
#if defined(__GNUC__) || defined(__clang__)
__attribute__((weak))
#endif
int kendryte_k230_ads1299_sdk_make_hal(
    const kendryte_k230_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    (void)cfg;
    (void)out_hal;
    return KENDRYTE_K230_ADS1299_BIND_ERR_SDK;
}

int kendryte_k230_ads1299_make_hal(
    const kendryte_k230_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    int rc;

    if (cfg == NULL || out_hal == NULL) {
        return KENDRYTE_K230_ADS1299_BIND_ERR_ARGUMENT;
    }

    if (!kendryte_k230_ads1299_board_config_is_complete(cfg)) {
        return KENDRYTE_K230_ADS1299_BIND_ERR_CONFIG;
    }

    /* Fail closed: callers never receive stale callbacks after a failed bind. */
    out_hal->user = NULL;
    out_hal->spi_transfer = NULL;
    out_hal->pin_write = NULL;
    out_hal->pin_read = NULL;
    out_hal->delay_us = NULL;

    rc = kendryte_k230_ads1299_sdk_make_hal(cfg, out_hal);
    if (rc != KENDRYTE_K230_ADS1299_BIND_OK) {
        out_hal->user = NULL;
        out_hal->spi_transfer = NULL;
        out_hal->pin_write = NULL;
        out_hal->pin_read = NULL;
        out_hal->delay_us = NULL;
        return KENDRYTE_K230_ADS1299_BIND_ERR_SDK;
    }

    if (out_hal->spi_transfer == NULL || out_hal->pin_write == NULL ||
        out_hal->pin_read == NULL || out_hal->delay_us == NULL) {
        out_hal->user = NULL;
        out_hal->spi_transfer = NULL;
        out_hal->pin_write = NULL;
        out_hal->pin_read = NULL;
        out_hal->delay_us = NULL;
        return KENDRYTE_K230_ADS1299_BIND_ERR_SDK;
    }

    return KENDRYTE_K230_ADS1299_BIND_OK;
}
