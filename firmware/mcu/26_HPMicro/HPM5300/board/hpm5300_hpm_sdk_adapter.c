/*
 * Optional HPMicro hpm_sdk (RISC-V) adapter for HPM5300.
 *
 * This translation unit is intentionally opt-in. Define HPM5300_ADS1299_ENABLE_HPM_SDK_ADAPTER=1 inside
 * a real HPMicro hpm_sdk (RISC-V) project after assigning board resources in
 * board/board_ads1299_config.h. Generic host builds leave it disabled so
 * host tests stay independent of vendor headers.
 *
 * Transport invariants: SPI Master/Controller, Mode 1 (CPOL=0, CPHA=1),
 * 8-bit transfers, MSB-first, software-owned CS. ADS1299 register and frame
 * protocol logic remains exclusively in firmware/core_driver/ads1299.
 */

#include "board_ads1299_binding.h"

#if defined(HPM5300_ADS1299_ENABLE_HPM_SDK_ADAPTER)

#include <stddef.h>
#include <stdint.h>

#include "hpm_spi_drv.h"
#include "hpm_gpio_drv.h"
#include "hpm_clock_drv.h"

extern SPI_Type *ads1299_board_get_spi(int32_t instance);
extern void ads1299_board_gpio_write(int32_t pin_id, int level);
extern int ads1299_board_gpio_read(int32_t pin_id);

typedef struct {
    SPI_Type *spi;
    hpm5300_ads1299_board_config_t cfg;
} hpm5300_ads1299_sdk_context_t;

static hpm5300_ads1299_sdk_context_t g_ctx;

static int resolve_board_pin(const hpm5300_ads1299_board_config_t *cfg,
                             ads1299_platform_pin_t pin,
                             hpm5300_board_resource_t *out_raw)
{
    hpm5300_board_resource_t raw = HPM5300_BOARD_RESOURCE_UNASSIGNED;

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
    if (raw == HPM5300_BOARD_RESOURCE_UNASSIGNED) {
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
    hpm5300_ads1299_sdk_context_t *ctx = (hpm5300_ads1299_sdk_context_t *)user;
    if (ctx == NULL || len == 0u || (tx == NULL && rx == NULL)) {
        return -1;
    }
    spi_control_config_t ctrl = {0};
    if (ctx->spi == NULL) {
        return -1;
    }
    spi_master_get_default_control_config(&ctrl);
    ctrl.master_config.cmd_enable = false;
    ctrl.master_config.addr_enable = false;
    ctrl.common_config.trans_mode = (tx && rx) ? spi_trans_write_read_together
                                  : (tx ? spi_trans_write_only : spi_trans_read_only);
    hpm_stat_t st = spi_transfer(ctx->spi, &ctrl, NULL, NULL,
                                 (uint8_t *)tx, tx ? (uint32_t)len : 0u,
                                 rx, rx ? (uint32_t)len : 0u);
    return (st == status_success) ? 0 : -1;
}

static void sdk_pin_write(void *user, ads1299_platform_pin_t pin, int level)
{
    hpm5300_ads1299_sdk_context_t *ctx = (hpm5300_ads1299_sdk_context_t *)user;
    hpm5300_board_resource_t raw = HPM5300_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return;
    }
    ads1299_board_gpio_write(raw, level ? 1 : 0);
}

static int sdk_pin_read(void *user, ads1299_platform_pin_t pin)
{
    hpm5300_ads1299_sdk_context_t *ctx = (hpm5300_ads1299_sdk_context_t *)user;
    hpm5300_board_resource_t raw = HPM5300_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return 1;
    }
    return ads1299_board_gpio_read(raw) ? 1 : 0;
}

static void sdk_delay_us(void *user, uint32_t delay_us)
{
    (void)user;
    clock_cpu_delay_us(delay_us);
}

int hpm5300_ads1299_sdk_make_hal(
    const hpm5300_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    if (cfg == NULL || out_hal == NULL ||
        !hpm5300_ads1299_board_config_is_complete(cfg)) {
        return HPM5300_ADS1299_BIND_ERR_CONFIG;
    }

    g_ctx.cfg = *cfg;
    g_ctx.spi = ads1299_board_get_spi(cfg->spi_instance);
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
    return HPM5300_ADS1299_BIND_OK;
}

#endif /* HPM5300_ADS1299_ENABLE_HPM_SDK_ADAPTER */
