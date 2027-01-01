/*
 * Optional Renesas RL78 Smart Configurator adapter for RL78.
 *
 * This translation unit is intentionally opt-in. Define RL78_ADS1299_ENABLE_RL78_SC_ADAPTER=1 inside
 * a real Renesas RL78 Smart Configurator project after assigning board resources in
 * board/board_ads1299_config.h. Generic host builds leave it disabled so
 * host tests stay independent of vendor headers.
 *
 * Transport invariants: SPI Master/Controller, Mode 1 (CPOL=0, CPHA=1),
 * 8-bit transfers, MSB-first, software-owned CS. ADS1299 register and frame
 * protocol logic remains exclusively in firmware/core_driver/ads1299.
 */

#include "board_ads1299_binding.h"

#if defined(RL78_ADS1299_ENABLE_RL78_SC_ADAPTER)

#include <stddef.h>
#include <stdint.h>

#include "r_cg_macrodriver.h"

extern int ads1299_rl78_csi_transfer(int32_t instance, const uint8_t *tx, uint8_t *rx, size_t len);
extern void ads1299_rl78_gpio_write(int32_t pin_id, int level);
extern int ads1299_rl78_gpio_read(int32_t pin_id);
extern void ads1299_rl78_delay_us(uint32_t us);

typedef struct {
    int32_t instance;
    rl78_ads1299_board_config_t cfg;
} rl78_ads1299_sdk_context_t;

static rl78_ads1299_sdk_context_t g_ctx;

static int resolve_board_pin(const rl78_ads1299_board_config_t *cfg,
                             ads1299_platform_pin_t pin,
                             rl78_board_resource_t *out_raw)
{
    rl78_board_resource_t raw = RL78_BOARD_RESOURCE_UNASSIGNED;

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
    if (raw == RL78_BOARD_RESOURCE_UNASSIGNED) {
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
    rl78_ads1299_sdk_context_t *ctx = (rl78_ads1299_sdk_context_t *)user;
    if (ctx == NULL || len == 0u || (tx == NULL && rx == NULL)) {
        return -1;
    }
    return ads1299_rl78_csi_transfer(ctx->instance, tx, rx, len);
}

static void sdk_pin_write(void *user, ads1299_platform_pin_t pin, int level)
{
    rl78_ads1299_sdk_context_t *ctx = (rl78_ads1299_sdk_context_t *)user;
    rl78_board_resource_t raw = RL78_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return;
    }
    ads1299_rl78_gpio_write(raw, level ? 1 : 0);
}

static int sdk_pin_read(void *user, ads1299_platform_pin_t pin)
{
    rl78_ads1299_sdk_context_t *ctx = (rl78_ads1299_sdk_context_t *)user;
    rl78_board_resource_t raw = RL78_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return 1;
    }
    return ads1299_rl78_gpio_read(raw) ? 1 : 0;
}

static void sdk_delay_us(void *user, uint32_t delay_us)
{
    (void)user;
    ads1299_rl78_delay_us(delay_us);
}

int rl78_ads1299_sdk_make_hal(
    const rl78_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    if (cfg == NULL || out_hal == NULL ||
        !rl78_ads1299_board_config_is_complete(cfg)) {
        return RL78_ADS1299_BIND_ERR_CONFIG;
    }

    g_ctx.cfg = *cfg;
    g_ctx.instance = cfg->spi_instance;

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
    return RL78_ADS1299_BIND_OK;
}

#endif /* RL78_ADS1299_ENABLE_RL78_SC_ADAPTER */
