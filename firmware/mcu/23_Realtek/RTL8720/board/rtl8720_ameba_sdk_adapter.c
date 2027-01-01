/*
 * Optional Realtek Ameba SDK adapter for RTL8720.
 *
 * This translation unit is intentionally opt-in. Define RTL8720_ADS1299_ENABLE_AMEBA_SDK_ADAPTER=1 inside
 * a real Realtek Ameba SDK project after assigning board resources in
 * board/board_ads1299_config.h. Generic host builds leave it disabled so
 * host tests stay independent of vendor headers.
 *
 * Transport invariants: SPI Master/Controller, Mode 1 (CPOL=0, CPHA=1),
 * 8-bit transfers, MSB-first, software-owned CS. ADS1299 register and frame
 * protocol logic remains exclusively in firmware/core_driver/ads1299.
 */

#include "board_ads1299_binding.h"

#if defined(RTL8720_ADS1299_ENABLE_AMEBA_SDK_ADAPTER)

#include <stddef.h>
#include <stdint.h>

#include "spi_api.h"
#include "spi_ex_api.h"
#include "gpio_api.h"
#include "wait_api.h"

extern spi_t *ads1299_board_get_spi(int32_t instance);
extern gpio_t *ads1299_board_get_gpio(int32_t pin_id);

typedef struct {
    spi_t *spi;
    rtl8720_ads1299_board_config_t cfg;
} rtl8720_ads1299_sdk_context_t;

static rtl8720_ads1299_sdk_context_t g_ctx;

static int resolve_board_pin(const rtl8720_ads1299_board_config_t *cfg,
                             ads1299_platform_pin_t pin,
                             rtl8720_board_resource_t *out_raw)
{
    rtl8720_board_resource_t raw = RTL8720_BOARD_RESOURCE_UNASSIGNED;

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
    if (raw == RTL8720_BOARD_RESOURCE_UNASSIGNED) {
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
    rtl8720_ads1299_sdk_context_t *ctx = (rtl8720_ads1299_sdk_context_t *)user;
    if (ctx == NULL || len == 0u || (tx == NULL && rx == NULL)) {
        return -1;
    }
    if (ctx->spi == NULL) {
        return -1;
    }
    for (size_t i = 0u; i < len; ++i) {
        int tx_b = (tx != NULL) ? (int)tx[i] : 0;
        int rx_b = spi_master_write(ctx->spi, tx_b);
        if (rx != NULL) {
            rx[i] = (uint8_t)(rx_b & 0xFF);
        }
    }
    return 0;
}

static void sdk_pin_write(void *user, ads1299_platform_pin_t pin, int level)
{
    rtl8720_ads1299_sdk_context_t *ctx = (rtl8720_ads1299_sdk_context_t *)user;
    rtl8720_board_resource_t raw = RTL8720_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return;
    }
    gpio_t *pin_obj = ads1299_board_get_gpio(raw);
    if (pin_obj != NULL) {
        gpio_write(pin_obj, level ? 1 : 0);
    }
}

static int sdk_pin_read(void *user, ads1299_platform_pin_t pin)
{
    rtl8720_ads1299_sdk_context_t *ctx = (rtl8720_ads1299_sdk_context_t *)user;
    rtl8720_board_resource_t raw = RTL8720_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return 1;
    }
    gpio_t *pin_obj = ads1299_board_get_gpio(raw);
    if (pin_obj == NULL) {
        return 1;
    }
    return gpio_read(pin_obj) ? 1 : 0;
}

static void sdk_delay_us(void *user, uint32_t delay_us)
{
    (void)user;
    wait_us((int)delay_us);
}

int rtl8720_ads1299_sdk_make_hal(
    const rtl8720_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    if (cfg == NULL || out_hal == NULL ||
        !rtl8720_ads1299_board_config_is_complete(cfg)) {
        return RTL8720_ADS1299_BIND_ERR_CONFIG;
    }

    g_ctx.cfg = *cfg;
    g_ctx.spi = ads1299_board_get_spi(cfg->spi_instance);
    if (g_ctx.spi == NULL) {
        return -3;
    }
    spi_format(g_ctx.spi, 8, 1, 0); /* 8-bit, Mode 1 (CPOL=0, CPHA=1), Master */
    spi_frequency(g_ctx.spi, (int)cfg->spi_hz);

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
    return RTL8720_ADS1299_BIND_OK;
}

#endif /* RTL8720_ADS1299_ENABLE_AMEBA_SDK_ADAPTER */
