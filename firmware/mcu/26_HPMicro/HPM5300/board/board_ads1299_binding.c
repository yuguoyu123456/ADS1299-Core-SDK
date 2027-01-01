#include "board_ads1299_binding.h"

#include <stddef.h>

/*
 * Weak SDK seam for the HPM5300 board binding.
 *
 * A real HPMicro hpm_sdk (RISC-V) project supplies a strong definition of this
 * function (for example via board/hpm5300_hpm_sdk_adapter.c) and
 * translates cfg resource identifiers to board SPI and GPIO objects.
 *
 * Until a project provides the strong adapter, hpm5300_ads1299_make_hal()
 * intentionally fails closed with HPM5300_ADS1299_BIND_ERR_SDK.
 */
#if defined(__GNUC__) || defined(__clang__)
__attribute__((weak))
#endif
int hpm5300_ads1299_sdk_make_hal(
    const hpm5300_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    (void)cfg;
    (void)out_hal;
    return HPM5300_ADS1299_BIND_ERR_SDK;
}

int hpm5300_ads1299_make_hal(
    const hpm5300_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    int rc;

    if (cfg == NULL || out_hal == NULL) {
        return HPM5300_ADS1299_BIND_ERR_ARGUMENT;
    }

    if (!hpm5300_ads1299_board_config_is_complete(cfg)) {
        return HPM5300_ADS1299_BIND_ERR_CONFIG;
    }

    /* Fail closed: callers never receive stale callbacks after a failed bind. */
    out_hal->user = NULL;
    out_hal->spi_transfer = NULL;
    out_hal->pin_write = NULL;
    out_hal->pin_read = NULL;
    out_hal->delay_us = NULL;

    rc = hpm5300_ads1299_sdk_make_hal(cfg, out_hal);
    if (rc != HPM5300_ADS1299_BIND_OK) {
        out_hal->user = NULL;
        out_hal->spi_transfer = NULL;
        out_hal->pin_write = NULL;
        out_hal->pin_read = NULL;
        out_hal->delay_us = NULL;
        return HPM5300_ADS1299_BIND_ERR_SDK;
    }

    if (out_hal->spi_transfer == NULL || out_hal->pin_write == NULL ||
        out_hal->pin_read == NULL || out_hal->delay_us == NULL) {
        out_hal->user = NULL;
        out_hal->spi_transfer = NULL;
        out_hal->pin_write = NULL;
        out_hal->pin_read = NULL;
        out_hal->delay_us = NULL;
        return HPM5300_ADS1299_BIND_ERR_SDK;
    }

    return HPM5300_ADS1299_BIND_OK;
}
