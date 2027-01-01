/*
 * Optional GigaDevice GD32 Firmware Library adapter for GD32VW553.
 *
 * This translation unit is intentionally opt-in. Define GD32VW553_ADS1299_ENABLE_GD32_SPL_ADAPTER=1 inside
 * a real GigaDevice GD32 Firmware Library project after assigning board resources in
 * board/board_ads1299_config.h. Generic host builds leave it disabled so
 * host tests stay independent of vendor headers.
 *
 * Transport invariants: SPI Master/Controller, Mode 1 (CPOL=0, CPHA=1),
 * 8-bit transfers, MSB-first, software-owned CS. ADS1299 register and frame
 * protocol logic remains exclusively in firmware/core_driver/ads1299.
 */

#include "board_ads1299_binding.h"

#if defined(GD32VW553_ADS1299_ENABLE_GD32_SPL_ADAPTER)

#include <stddef.h>
#include <stdint.h>

#include "gd32_board_spi.h"

extern uint32_t ads1299_board_get_spi(int32_t instance);
extern void ads1299_board_gpio_write(int32_t pin_id, int level);
extern int ads1299_board_gpio_read(int32_t pin_id);
extern void ads1299_board_delay_us(uint32_t us);

typedef struct {
    uint32_t spi_periph;
    gd32vw553_ads1299_board_config_t cfg;
} gd32vw553_ads1299_sdk_context_t;

static gd32vw553_ads1299_sdk_context_t g_ctx;

static int resolve_board_pin(const gd32vw553_ads1299_board_config_t *cfg,
                             ads1299_platform_pin_t pin,
                             gd32vw553_board_resource_t *out_raw)
{
    gd32vw553_board_resource_t raw = GD32VW553_BOARD_RESOURCE_UNASSIGNED;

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
    if (raw == GD32VW553_BOARD_RESOURCE_UNASSIGNED) {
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
    gd32vw553_ads1299_sdk_context_t *ctx = (gd32vw553_ads1299_sdk_context_t *)user;
    if (ctx == NULL || len == 0u || (tx == NULL && rx == NULL)) {
        return -1;
    }
    if (ctx->spi_periph == 0u) {
        return -1;
    }
    for (size_t i = 0u; i < len; ++i) {
        uint8_t out_b = (tx != NULL) ? tx[i] : 0x00u;
        while (RESET == spi_i2s_flag_get(ctx->spi_periph, SPI_FLAG_TBE)) {}
        spi_i2s_data_transmit(ctx->spi_periph, out_b);
        while (RESET == spi_i2s_flag_get(ctx->spi_periph, SPI_FLAG_RBNE)) {}
        uint8_t in_b = (uint8_t)spi_i2s_data_receive(ctx->spi_periph);
        if (rx != NULL) {
            rx[i] = in_b;
        }
    }
    while (SET == spi_i2s_flag_get(ctx->spi_periph, SPI_FLAG_TRANS)) {}
    return 0;
}

static void sdk_pin_write(void *user, ads1299_platform_pin_t pin, int level)
{
    gd32vw553_ads1299_sdk_context_t *ctx = (gd32vw553_ads1299_sdk_context_t *)user;
    gd32vw553_board_resource_t raw = GD32VW553_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return;
    }
    ads1299_board_gpio_write(raw, level ? 1 : 0);
}

static int sdk_pin_read(void *user, ads1299_platform_pin_t pin)
{
    gd32vw553_ads1299_sdk_context_t *ctx = (gd32vw553_ads1299_sdk_context_t *)user;
    gd32vw553_board_resource_t raw = GD32VW553_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return 1;
    }
    return ads1299_board_gpio_read(raw) ? 1 : 0;
}

static void sdk_delay_us(void *user, uint32_t delay_us)
{
    (void)user;
    ads1299_board_delay_us(delay_us);
}

int gd32vw553_ads1299_sdk_make_hal(
    const gd32vw553_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    if (cfg == NULL || out_hal == NULL ||
        !gd32vw553_ads1299_board_config_is_complete(cfg)) {
        return GD32VW553_ADS1299_BIND_ERR_CONFIG;
    }

    g_ctx.cfg = *cfg;
    g_ctx.spi_periph = ads1299_board_get_spi(cfg->spi_instance);
    if (g_ctx.spi_periph == 0u) {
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
    return GD32VW553_ADS1299_BIND_OK;
}

#endif /* GD32VW553_ADS1299_ENABLE_GD32_SPL_ADAPTER */
