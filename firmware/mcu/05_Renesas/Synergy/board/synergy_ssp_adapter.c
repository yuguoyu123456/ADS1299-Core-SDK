/*
 * Optional Renesas Synergy Software Package (SSP) adapter for Synergy.
 *
 * This translation unit is intentionally opt-in. Define SYNERGY_ADS1299_ENABLE_SSP_ADAPTER=1 inside
 * a real Renesas Synergy Software Package (SSP) project after assigning board resources in
 * board/board_ads1299_config.h. Generic host builds leave it disabled so
 * host tests stay independent of vendor headers.
 *
 * Transport invariants: SPI Master/Controller, Mode 1 (CPOL=0, CPHA=1),
 * 8-bit transfers, MSB-first, software-owned CS. ADS1299 register and frame
 * protocol logic remains exclusively in firmware/core_driver/ads1299.
 */

#include "board_ads1299_binding.h"

#if defined(SYNERGY_ADS1299_ENABLE_SSP_ADAPTER)

#include <stddef.h>
#include <stdint.h>

#include "hal_data.h"

extern const spi_instance_t *ads1299_board_get_spi(int32_t instance);
extern void ads1299_board_spi_wait_complete(void);

typedef struct {
    const spi_instance_t *spi;
    synergy_ads1299_board_config_t cfg;
} synergy_ads1299_sdk_context_t;

static synergy_ads1299_sdk_context_t g_ctx;

static int resolve_board_pin(const synergy_ads1299_board_config_t *cfg,
                             ads1299_platform_pin_t pin,
                             synergy_board_resource_t *out_raw)
{
    synergy_board_resource_t raw = SYNERGY_BOARD_RESOURCE_UNASSIGNED;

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
    if (raw == SYNERGY_BOARD_RESOURCE_UNASSIGNED) {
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
    synergy_ads1299_sdk_context_t *ctx = (synergy_ads1299_sdk_context_t *)user;
    if (ctx == NULL || len == 0u || (tx == NULL && rx == NULL)) {
        return -1;
    }
    if (ctx->spi == NULL || ctx->spi->p_api == NULL) {
        return -1;
    }
    if (ctx->spi->p_api->writeRead(ctx->spi->p_ctrl, tx, rx, (uint32_t)len, SPI_BIT_WIDTH_8_BITS) != SSP_SUCCESS) {
        return -1;
    }
    ads1299_board_spi_wait_complete();
    return 0;
}

static void sdk_pin_write(void *user, ads1299_platform_pin_t pin, int level)
{
    synergy_ads1299_sdk_context_t *ctx = (synergy_ads1299_sdk_context_t *)user;
    synergy_board_resource_t raw = SYNERGY_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return;
    }
    (void)g_ioport.p_api->pinWrite((ioport_port_pin_t)raw, level ? IOPORT_LEVEL_HIGH : IOPORT_LEVEL_LOW);
}

static int sdk_pin_read(void *user, ads1299_platform_pin_t pin)
{
    synergy_ads1299_sdk_context_t *ctx = (synergy_ads1299_sdk_context_t *)user;
    synergy_board_resource_t raw = SYNERGY_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return 1;
    }
    ioport_level_t val = IOPORT_LEVEL_HIGH;
    (void)g_ioport.p_api->pinRead((ioport_port_pin_t)raw, &val);
    return (val == IOPORT_LEVEL_HIGH) ? 1 : 0;
}

static void sdk_delay_us(void *user, uint32_t delay_us)
{
    (void)user;
    R_BSP_SoftwareDelay(delay_us, BSP_DELAY_UNITS_MICROSECONDS);
}

int synergy_ads1299_sdk_make_hal(
    const synergy_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    if (cfg == NULL || out_hal == NULL ||
        !synergy_ads1299_board_config_is_complete(cfg)) {
        return SYNERGY_ADS1299_BIND_ERR_CONFIG;
    }

    g_ctx.cfg = *cfg;
    g_ctx.spi = ads1299_board_get_spi(cfg->spi_instance);
    if (g_ctx.spi == NULL || g_ctx.spi->p_api == NULL) {
        return -3;
    }
    if (g_ctx.spi->p_api->open(g_ctx.spi->p_ctrl, g_ctx.spi->p_cfg) != SSP_SUCCESS) {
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
    return SYNERGY_ADS1299_BIND_OK;
}

#endif /* SYNERGY_ADS1299_ENABLE_SSP_ADAPTER */
