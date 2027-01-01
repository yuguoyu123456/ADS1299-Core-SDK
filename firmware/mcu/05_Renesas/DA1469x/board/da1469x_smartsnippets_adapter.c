/*
 * Optional Renesas SmartSnippets SDK (DA1469x) adapter for DA1469x.
 *
 * This translation unit is intentionally opt-in. Define DA1469X_ADS1299_ENABLE_SMARTSNIPPETS_ADAPTER=1 inside
 * a real Renesas SmartSnippets SDK (DA1469x) project after assigning board resources in
 * board/board_ads1299_config.h. Generic host builds leave it disabled so
 * host tests stay independent of vendor headers.
 *
 * Transport invariants: SPI Master/Controller, Mode 1 (CPOL=0, CPHA=1),
 * 8-bit transfers, MSB-first, software-owned CS. ADS1299 register and frame
 * protocol logic remains exclusively in firmware/core_driver/ads1299.
 */

#include "board_ads1299_binding.h"

#if defined(DA1469X_ADS1299_ENABLE_SMARTSNIPPETS_ADAPTER)

#include <stddef.h>
#include <stdint.h>

#include "ad_spi.h"
#include "hw_gpio.h"
#include "hw_clk.h"

extern const ad_spi_controller_conf_t *ads1299_board_get_spi_conf(int32_t instance);

typedef struct {
    ad_spi_handle_t spi;
    da1469x_ads1299_board_config_t cfg;
} da1469x_ads1299_sdk_context_t;

static da1469x_ads1299_sdk_context_t g_ctx;

static int resolve_board_pin(const da1469x_ads1299_board_config_t *cfg,
                             ads1299_platform_pin_t pin,
                             da1469x_board_resource_t *out_raw)
{
    da1469x_board_resource_t raw = DA1469X_BOARD_RESOURCE_UNASSIGNED;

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
    if (raw == DA1469X_BOARD_RESOURCE_UNASSIGNED) {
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
    da1469x_ads1299_sdk_context_t *ctx = (da1469x_ads1299_sdk_context_t *)user;
    if (ctx == NULL || len == 0u || (tx == NULL && rx == NULL)) {
        return -1;
    }
    if (ctx->spi == NULL) {
        return -1;
    }
    return (ad_spi_write_read(ctx->spi, tx, rx, len) == AD_SPI_ERROR_NONE) ? 0 : -1;
}

static void sdk_pin_write(void *user, ads1299_platform_pin_t pin, int level)
{
    da1469x_ads1299_sdk_context_t *ctx = (da1469x_ads1299_sdk_context_t *)user;
    da1469x_board_resource_t raw = DA1469X_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return;
    }
    HW_GPIO_PORT port = (HW_GPIO_PORT)((uint32_t)raw >> 8);
    HW_GPIO_PIN pin_n = (HW_GPIO_PIN)((uint32_t)raw & 0xFFu);
    if (level) {
        hw_gpio_set_active(port, pin_n);
    } else {
        hw_gpio_set_inactive(port, pin_n);
    }
}

static int sdk_pin_read(void *user, ads1299_platform_pin_t pin)
{
    da1469x_ads1299_sdk_context_t *ctx = (da1469x_ads1299_sdk_context_t *)user;
    da1469x_board_resource_t raw = DA1469X_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return 1;
    }
    HW_GPIO_PORT port = (HW_GPIO_PORT)((uint32_t)raw >> 8);
    HW_GPIO_PIN pin_n = (HW_GPIO_PIN)((uint32_t)raw & 0xFFu);
    return hw_gpio_get_pin_status(port, pin_n) ? 1 : 0;
}

static void sdk_delay_us(void *user, uint32_t delay_us)
{
    (void)user;
    hw_clk_delay_usec(delay_us);
}

int da1469x_ads1299_sdk_make_hal(
    const da1469x_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    if (cfg == NULL || out_hal == NULL ||
        !da1469x_ads1299_board_config_is_complete(cfg)) {
        return DA1469X_ADS1299_BIND_ERR_CONFIG;
    }

    g_ctx.cfg = *cfg;
    const ad_spi_controller_conf_t *conf = ads1299_board_get_spi_conf(cfg->spi_instance);
    if (conf == NULL) {
        return -3;
    }
    g_ctx.spi = ad_spi_open(conf);
    if (g_ctx.spi == NULL) {
        return -3;
    }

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
    return DA1469X_ADS1299_BIND_OK;
}

#endif /* DA1469X_ADS1299_ENABLE_SMARTSNIPPETS_ADAPTER */
