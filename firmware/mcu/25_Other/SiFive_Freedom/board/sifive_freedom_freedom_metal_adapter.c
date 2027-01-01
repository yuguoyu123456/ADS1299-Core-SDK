/*
 * Optional SiFive Freedom E SDK (Freedom Metal) adapter for SiFive_Freedom.
 *
 * This translation unit is intentionally opt-in. Define SIFIVE_FREEDOM_ADS1299_ENABLE_FREEDOM_METAL_ADAPTER=1 inside
 * a real SiFive Freedom E SDK (Freedom Metal) project after assigning board resources in
 * board/board_ads1299_config.h. Generic host builds leave it disabled so
 * host tests stay independent of vendor headers.
 *
 * Transport invariants: SPI Master/Controller, Mode 1 (CPOL=0, CPHA=1),
 * 8-bit transfers, MSB-first, software-owned CS. ADS1299 register and frame
 * protocol logic remains exclusively in firmware/core_driver/ads1299.
 */

#include "board_ads1299_binding.h"

#if defined(SIFIVE_FREEDOM_ADS1299_ENABLE_FREEDOM_METAL_ADAPTER)

#include <stddef.h>
#include <stdint.h>

#include <metal/spi.h>
#include <metal/gpio.h>
#include <metal/timer.h>

typedef struct {
    struct metal_spi *spi;
    struct metal_gpio *gpio;
    struct metal_spi_config spi_cfg;
    sifive_freedom_ads1299_board_config_t cfg;
} sifive_freedom_ads1299_sdk_context_t;

static sifive_freedom_ads1299_sdk_context_t g_ctx;

static int resolve_board_pin(const sifive_freedom_ads1299_board_config_t *cfg,
                             ads1299_platform_pin_t pin,
                             sifive_freedom_board_resource_t *out_raw)
{
    sifive_freedom_board_resource_t raw = SIFIVE_FREEDOM_BOARD_RESOURCE_UNASSIGNED;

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
    if (raw == SIFIVE_FREEDOM_BOARD_RESOURCE_UNASSIGNED) {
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
    sifive_freedom_ads1299_sdk_context_t *ctx = (sifive_freedom_ads1299_sdk_context_t *)user;
    if (ctx == NULL || len == 0u || (tx == NULL && rx == NULL)) {
        return -1;
    }
    if (ctx->spi == NULL) {
        return -1;
    }
    return (metal_spi_transfer(ctx->spi, &ctx->spi_cfg, len, (char *)tx, (char *)rx) == 0) ? 0 : -1;
}

static void sdk_pin_write(void *user, ads1299_platform_pin_t pin, int level)
{
    sifive_freedom_ads1299_sdk_context_t *ctx = (sifive_freedom_ads1299_sdk_context_t *)user;
    sifive_freedom_board_resource_t raw = SIFIVE_FREEDOM_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return;
    }
    if (ctx->gpio != NULL) {
        (void)metal_gpio_set_pin(ctx->gpio, (int)raw, level ? 1 : 0);
    }
}

static int sdk_pin_read(void *user, ads1299_platform_pin_t pin)
{
    sifive_freedom_ads1299_sdk_context_t *ctx = (sifive_freedom_ads1299_sdk_context_t *)user;
    sifive_freedom_board_resource_t raw = SIFIVE_FREEDOM_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return 1;
    }
    if (ctx->gpio == NULL) {
        return 1;
    }
    return metal_gpio_get_input_pin(ctx->gpio, (int)raw) ? 1 : 0;
}

static void sdk_delay_us(void *user, uint32_t delay_us)
{
    (void)user;
    volatile uint32_t spins = delay_us * 16u;
    while (spins-- != 0u) {}
}

int sifive_freedom_ads1299_sdk_make_hal(
    const sifive_freedom_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    if (cfg == NULL || out_hal == NULL ||
        !sifive_freedom_ads1299_board_config_is_complete(cfg)) {
        return SIFIVE_FREEDOM_ADS1299_BIND_ERR_CONFIG;
    }

    g_ctx.cfg = *cfg;
    g_ctx.spi = metal_spi_get_device((unsigned int)cfg->spi_instance);
    g_ctx.gpio = metal_gpio_get_device(0u);
    if (g_ctx.spi == NULL || g_ctx.gpio == NULL) {
        return -3;
    }
    metal_spi_init(g_ctx.spi, (int)cfg->spi_hz);
    g_ctx.spi_cfg.protocol = METAL_SPI_SINGLE;
    g_ctx.spi_cfg.polarity = 0;
    g_ctx.spi_cfg.phase = 1;
    g_ctx.spi_cfg.little_endian = 0;
    g_ctx.spi_cfg.cs_active_high = 0;
    g_ctx.spi_cfg.csid = 0;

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
    return SIFIVE_FREEDOM_ADS1299_BIND_OK;
}

#endif /* SIFIVE_FREEDOM_ADS1299_ENABLE_FREEDOM_METAL_ADAPTER */
