/*
 * Optional WinnerMicro WM-SDK adapter for W801.
 *
 * This translation unit is intentionally opt-in. Define W801_ADS1299_ENABLE_WM_SDK_ADAPTER=1 inside
 * a real WinnerMicro WM-SDK project after assigning board resources in
 * board/board_ads1299_config.h. Generic host builds leave it disabled so
 * host tests stay independent of vendor headers.
 *
 * Transport invariants: SPI Master/Controller, Mode 1 (CPOL=0, CPHA=1),
 * 8-bit transfers, MSB-first, software-owned CS. ADS1299 register and frame
 * protocol logic remains exclusively in firmware/core_driver/ads1299.
 */

#include "board_ads1299_binding.h"

#if defined(W801_ADS1299_ENABLE_WM_SDK_ADAPTER)

#include <stddef.h>
#include <stdint.h>

#include "wm_hostspi.h"
#include "wm_gpio.h"

extern void ads1299_board_delay_us(uint32_t us);

typedef struct {
    uint8_t initialized;
    w801_ads1299_board_config_t cfg;
} w801_ads1299_sdk_context_t;

static w801_ads1299_sdk_context_t g_ctx;

static int resolve_board_pin(const w801_ads1299_board_config_t *cfg,
                             ads1299_platform_pin_t pin,
                             w801_board_resource_t *out_raw)
{
    w801_board_resource_t raw = W801_BOARD_RESOURCE_UNASSIGNED;

    if (cfg == NULL || out_raw == NULL) {
        return -1;
    }
    switch (pin) {
        case ADS1299_PIN_CS:    raw = cfg->pin_cs;    break;
        case ADS1299_PIN_RESET: raw = cfg->pin_reset; break;
        case ADS1299_PIN_PWDN:  raw = cfg->pin_pwdn;  break;
        case ADS1299_PIN_START: raw = cfg->pin_start; break;
        case ADS1299_PIN_DRDY:  raw = cfg->pin_drdy;  break;
        default:                return -1;
    }
    if (raw == W801_BOARD_RESOURCE_UNASSIGNED) {
        return -1;
    }
    *out_raw = raw;
    return 0;
}

static int sdk_spi_transfer(void *user,
                            const uint8_t *tx,
                            uint8_t *rx,
                            size_t len)
{
    w801_ads1299_sdk_context_t *ctx = (w801_ads1299_sdk_context_t *)user;
    if (ctx == NULL || len == 0u || (tx == NULL && rx == NULL)) {
        return -1;
    }
    if (tx != NULL && rx != NULL) {
        for (size_t i = 0u; i < len; ++i) {
            uint8_t t = tx[i];
            uint8_t r = 0u;
            if (tls_spi_read_with_cmd(&t, 1u, &r, 1u) != TLS_SPI_STATUS_OK) return -1;
            rx[i] = r;
        }
        return 0;
    } else if (tx != NULL) {
        return (tls_spi_write(tx, (uint32_t)len) == TLS_SPI_STATUS_OK) ? 0 : -1;
    } else if (rx != NULL) {
        return (tls_spi_read(rx, (uint32_t)len) == TLS_SPI_STATUS_OK) ? 0 : -1;
    }
    return -1;
}

static void sdk_pin_write(void *user, ads1299_platform_pin_t pin, int level)
{
    w801_ads1299_sdk_context_t *ctx = (w801_ads1299_sdk_context_t *)user;
    w801_board_resource_t raw = W801_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return;
    }
    tls_gpio_write((enum tls_io_name)raw, level ? 1u : 0u);
}

static int sdk_pin_read(void *user, ads1299_platform_pin_t pin)
{
    w801_ads1299_sdk_context_t *ctx = (w801_ads1299_sdk_context_t *)user;
    w801_board_resource_t raw = W801_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return 1;
    }
    return tls_gpio_read((enum tls_io_name)raw) ? 1 : 0;
}

static void sdk_delay_us(void *user, uint32_t delay_us)
{
    (void)user;
    ads1299_board_delay_us(delay_us);
}

int w801_ads1299_sdk_make_hal(
    const w801_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    if (cfg == NULL || out_hal == NULL ||
        !w801_ads1299_board_config_is_complete(cfg)) {
        return W801_ADS1299_BIND_ERR_CONFIG;
    }

    g_ctx.cfg = *cfg;
    if (tls_spi_setup(TLS_SPI_MODE_1, TLS_SPI_CS_LOW, cfg->spi_hz) != TLS_SPI_STATUS_OK) {
        return -3;
    }
    g_ctx.initialized = 1u;

    /* Safe inactive defaults before shared core reset/probe sequence begins. */
    sdk_pin_write(&g_ctx, ADS1299_PIN_CS, 1);
    sdk_pin_write(&g_ctx, ADS1299_PIN_START, 0);
    sdk_pin_write(&g_ctx, ADS1299_PIN_RESET, 1);
    sdk_pin_write(&g_ctx, ADS1299_PIN_PWDN, 1);

    out_hal->user = &g_ctx;
    out_hal->spi_transfer = sdk_spi_transfer;
    out_hal->pin_write = sdk_pin_write;
    out_hal->pin_read = sdk_pin_read;
    out_hal->delay_us = sdk_delay_us;
    return W801_ADS1299_BIND_OK;
}

#endif /* W801_ADS1299_ENABLE_WM_SDK_ADAPTER */
