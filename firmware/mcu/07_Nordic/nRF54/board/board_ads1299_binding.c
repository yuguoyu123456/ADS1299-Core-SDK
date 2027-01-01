#include "board_ads1299_binding.h"

#include <stddef.h>

/*
 * Weak SDK seam for the nRF54 board binding.
 *
 * A real Nordic nRF Connect SDK (Zephyr) project supplies a strong definition of this
 * function (for example via board/nrf54_nrf_connect_adapter.c) and
 * translates cfg resource identifiers to board SPI and GPIO objects.
 *
 * Until a project provides the strong adapter, nrf54_ads1299_make_hal()
 * intentionally fails closed with NRF54_ADS1299_BIND_ERR_SDK.
 */
#if defined(__GNUC__) || defined(__clang__)
__attribute__((weak))
#endif
int nrf54_ads1299_sdk_make_hal(
    const nrf54_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    (void)cfg;
    (void)out_hal;
    return NRF54_ADS1299_BIND_ERR_SDK;
}

int nrf54_ads1299_make_hal(
    const nrf54_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    int rc;

    if (cfg == NULL || out_hal == NULL) {
        return NRF54_ADS1299_BIND_ERR_ARGUMENT;
    }

    if (!nrf54_ads1299_board_config_is_complete(cfg)) {
        return NRF54_ADS1299_BIND_ERR_CONFIG;
    }

    /* Fail closed: callers never receive stale callbacks after a failed bind. */
    out_hal->user = NULL;
    out_hal->spi_transfer = NULL;
    out_hal->pin_write = NULL;
    out_hal->pin_read = NULL;
    out_hal->delay_us = NULL;

    rc = nrf54_ads1299_sdk_make_hal(cfg, out_hal);
    if (rc != NRF54_ADS1299_BIND_OK) {
        out_hal->user = NULL;
        out_hal->spi_transfer = NULL;
        out_hal->pin_write = NULL;
        out_hal->pin_read = NULL;
        out_hal->delay_us = NULL;
        return NRF54_ADS1299_BIND_ERR_SDK;
    }

    if (out_hal->spi_transfer == NULL || out_hal->pin_write == NULL ||
        out_hal->pin_read == NULL || out_hal->delay_us == NULL) {
        out_hal->user = NULL;
        out_hal->spi_transfer = NULL;
        out_hal->pin_write = NULL;
        out_hal->pin_read = NULL;
        out_hal->delay_us = NULL;
        return NRF54_ADS1299_BIND_ERR_SDK;
    }

    return NRF54_ADS1299_BIND_OK;
}
