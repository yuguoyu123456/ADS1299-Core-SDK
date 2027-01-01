/*
 * Optional Telink BLE SDK (TLSR825x) adapter for Telink_TLSR825x.
 *
 * This translation unit is intentionally opt-in. Define TELINK_TLSR825X_ADS1299_ENABLE_TELINK_SDK_ADAPTER=1 inside
 * a real Telink BLE SDK (TLSR825x) project after assigning board resources in
 * board/board_ads1299_config.h. Generic host builds leave it disabled so
 * host tests stay independent of vendor headers.
 *
 * Transport invariants: SPI Master/Controller, Mode 1 (CPOL=0, CPHA=1),
 * 8-bit transfers, MSB-first, software-owned CS. ADS1299 register and frame
 * protocol logic remains exclusively in firmware/core_driver/ads1299.
 */

#include "board_ads1299_binding.h"

#if defined(TELINK_TLSR825X_ADS1299_ENABLE_TELINK_SDK_ADAPTER)

#include <stddef.h>
#include <stdint.h>

#include "drivers.h"

typedef struct {
    uint8_t initialized;
    telink_tlsr825x_ads1299_board_config_t cfg;
} telink_tlsr825x_ads1299_sdk_context_t;

static telink_tlsr825x_ads1299_sdk_context_t g_ctx;

static int resolve_board_pin(const telink_tlsr825x_ads1299_board_config_t *cfg,
                             ads1299_platform_pin_t pin,
                             telink_tlsr825x_board_resource_t *out_raw)
{
    telink_tlsr825x_board_resource_t raw = TELINK_TLSR825X_BOARD_RESOURCE_UNASSIGNED;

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
    if (raw == TELINK_TLSR825X_BOARD_RESOURCE_UNASSIGNED) {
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
    telink_tlsr825x_ads1299_sdk_context_t *ctx = (telink_tlsr825x_ads1299_sdk_context_t *)user;
    if (ctx == NULL || len == 0u || (tx == NULL && rx == NULL)) {
        return -1;
    }
    if (tx != NULL && rx != NULL) {
        spi_write_read((unsigned char *)tx, (int)len, rx, (int)len);
    } else if (tx != NULL) {
        spi_write((unsigned char *)tx, (int)len, NULL, 0, (GPIO_PinTypeDef)ctx->cfg.pin_cs);
    } else if (rx != NULL) {
        spi_read(NULL, 0, rx, (int)len, (GPIO_PinTypeDef)ctx->cfg.pin_cs);
    } else {
        return -1;
    }
    return 0;
}

static void sdk_pin_write(void *user, ads1299_platform_pin_t pin, int level)
{
    telink_tlsr825x_ads1299_sdk_context_t *ctx = (telink_tlsr825x_ads1299_sdk_context_t *)user;
    telink_tlsr825x_board_resource_t raw = TELINK_TLSR825X_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return;
    }
    gpio_write((GPIO_PinTypeDef)raw, level ? 1u : 0u);
}

static int sdk_pin_read(void *user, ads1299_platform_pin_t pin)
{
    telink_tlsr825x_ads1299_sdk_context_t *ctx = (telink_tlsr825x_ads1299_sdk_context_t *)user;
    telink_tlsr825x_board_resource_t raw = TELINK_TLSR825X_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return 1;
    }
    return gpio_read((GPIO_PinTypeDef)raw) ? 1 : 0;
}

static void sdk_delay_us(void *user, uint32_t delay_us)
{
    (void)user;
    sleep_us(delay_us);
}

int telink_tlsr825x_ads1299_sdk_make_hal(
    const telink_tlsr825x_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    if (cfg == NULL || out_hal == NULL ||
        !telink_tlsr825x_ads1299_board_config_is_complete(cfg)) {
        return TELINK_TLSR825X_ADS1299_BIND_ERR_CONFIG;
    }

    g_ctx.cfg = *cfg;
    spi_master_init(cfg->spi_hz, SPI_MODE1);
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
    return TELINK_TLSR825X_ADS1299_BIND_OK;
}

#endif /* TELINK_TLSR825X_ADS1299_ENABLE_TELINK_SDK_ADAPTER */
