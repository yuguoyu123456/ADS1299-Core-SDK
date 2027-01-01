/*
 * Optional Microchip MPLAB Harmony v3 adapter for PIC32CZ_CA80.
 *
 * This translation unit is intentionally opt-in. Define PIC32CZ_CA80_ADS1299_ENABLE_HARMONY3_ADAPTER=1 inside
 * a real Microchip MPLAB Harmony v3 project after assigning board resources in
 * board/board_ads1299_config.h. Generic host builds leave it disabled so
 * host tests stay independent of vendor headers.
 *
 * Transport invariants: SPI Master/Controller, Mode 1 (CPOL=0, CPHA=1),
 * 8-bit transfers, MSB-first, software-owned CS. ADS1299 register and frame
 * protocol logic remains exclusively in firmware/core_driver/ads1299.
 */

#include "board_ads1299_binding.h"

#if defined(PIC32CZ_CA80_ADS1299_ENABLE_HARMONY3_ADAPTER)

#include <stddef.h>
#include <stdint.h>

#include <stdbool.h>
#include "definitions.h"

extern bool ads1299_harmony_spi_write_read(int32_t instance, void *tx, size_t tx_len, void *rx, size_t rx_len);
extern void ads1299_harmony_gpio_write(int32_t pin_id, int level);
extern int ads1299_harmony_gpio_read(int32_t pin_id);
extern void ads1299_harmony_delay_us(uint32_t us);

typedef struct {
    int32_t instance;
    pic32cz_ca80_ads1299_board_config_t cfg;
} pic32cz_ca80_ads1299_sdk_context_t;

static pic32cz_ca80_ads1299_sdk_context_t g_ctx;

static int resolve_board_pin(const pic32cz_ca80_ads1299_board_config_t *cfg,
                             ads1299_platform_pin_t pin,
                             pic32cz_ca80_board_resource_t *out_raw)
{
    pic32cz_ca80_board_resource_t raw = PIC32CZ_CA80_BOARD_RESOURCE_UNASSIGNED;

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
    if (raw == PIC32CZ_CA80_BOARD_RESOURCE_UNASSIGNED) {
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
    pic32cz_ca80_ads1299_sdk_context_t *ctx = (pic32cz_ca80_ads1299_sdk_context_t *)user;
    if (ctx == NULL || len == 0u || (tx == NULL && rx == NULL)) {
        return -1;
    }
    bool ok = ads1299_harmony_spi_write_read(ctx->instance, (void *)tx, tx ? len : 0u, rx, rx ? len : 0u);
    return ok ? 0 : -1;
}

static void sdk_pin_write(void *user, ads1299_platform_pin_t pin, int level)
{
    pic32cz_ca80_ads1299_sdk_context_t *ctx = (pic32cz_ca80_ads1299_sdk_context_t *)user;
    pic32cz_ca80_board_resource_t raw = PIC32CZ_CA80_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return;
    }
    ads1299_harmony_gpio_write(raw, level ? 1 : 0);
}

static int sdk_pin_read(void *user, ads1299_platform_pin_t pin)
{
    pic32cz_ca80_ads1299_sdk_context_t *ctx = (pic32cz_ca80_ads1299_sdk_context_t *)user;
    pic32cz_ca80_board_resource_t raw = PIC32CZ_CA80_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return 1;
    }
    return ads1299_harmony_gpio_read(raw) ? 1 : 0;
}

static void sdk_delay_us(void *user, uint32_t delay_us)
{
    (void)user;
    ads1299_harmony_delay_us(delay_us);
}

int pic32cz_ca80_ads1299_sdk_make_hal(
    const pic32cz_ca80_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    if (cfg == NULL || out_hal == NULL ||
        !pic32cz_ca80_ads1299_board_config_is_complete(cfg)) {
        return PIC32CZ_CA80_ADS1299_BIND_ERR_CONFIG;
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
    return PIC32CZ_CA80_ADS1299_BIND_OK;
}

#endif /* PIC32CZ_CA80_ADS1299_ENABLE_HARMONY3_ADAPTER */
