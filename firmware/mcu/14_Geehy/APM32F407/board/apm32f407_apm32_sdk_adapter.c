/*
 * Optional Geehy APM32 SDK adapter for APM32F407.
 *
 * This translation unit is intentionally opt-in. Define APM32F407_ADS1299_ENABLE_APM32_SDK_ADAPTER=1 inside
 * a real Geehy APM32 SDK project after assigning board resources in
 * board/board_ads1299_config.h. Generic host builds leave it disabled so
 * host tests stay independent of vendor headers.
 *
 * Transport invariants: SPI Master/Controller, Mode 1 (CPOL=0, CPHA=1),
 * 8-bit transfers, MSB-first, software-owned CS. ADS1299 register and frame
 * protocol logic remains exclusively in firmware/core_driver/ads1299.
 */

#include "board_ads1299_binding.h"

#if defined(APM32F407_ADS1299_ENABLE_APM32_SDK_ADAPTER)

#include <stddef.h>
#include <stdint.h>

#include "apm32_board_spi.h"

extern SPI_T *ads1299_board_get_spi(int32_t instance);
extern void ads1299_board_gpio_write(int32_t pin_id, int level);
extern int ads1299_board_gpio_read(int32_t pin_id);
extern void ads1299_board_delay_us(uint32_t us);

typedef struct {
    SPI_T *spi;
    apm32f407_ads1299_board_config_t cfg;
} apm32f407_ads1299_sdk_context_t;

static apm32f407_ads1299_sdk_context_t g_ctx;

static int resolve_board_pin(const apm32f407_ads1299_board_config_t *cfg,
                             ads1299_platform_pin_t pin,
                             apm32f407_board_resource_t *out_raw)
{
    apm32f407_board_resource_t raw = APM32F407_BOARD_RESOURCE_UNASSIGNED;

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
    if (raw == APM32F407_BOARD_RESOURCE_UNASSIGNED) {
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
    apm32f407_ads1299_sdk_context_t *ctx = (apm32f407_ads1299_sdk_context_t *)user;
    if (ctx == NULL || len == 0u || (tx == NULL && rx == NULL)) {
        return -1;
    }
    if (ctx->spi == NULL) {
        return -1;
    }
    for (size_t i = 0u; i < len; ++i) {
        uint8_t out_b = (tx != NULL) ? tx[i] : 0x00u;
        while (SPI_I2S_ReadStatusFlag(ctx->spi, SPI_FLAG_TXBE) == RESET) {}
        SPI_I2S_TxData(ctx->spi, out_b);
        while (SPI_I2S_ReadStatusFlag(ctx->spi, SPI_FLAG_RXBNE) == RESET) {}
        uint8_t in_b = (uint8_t)SPI_I2S_RxData(ctx->spi);
        if (rx != NULL) {
            rx[i] = in_b;
        }
    }
    while (SPI_I2S_ReadStatusFlag(ctx->spi, SPI_FLAG_BSY) != RESET) {}
    return 0;
}

static void sdk_pin_write(void *user, ads1299_platform_pin_t pin, int level)
{
    apm32f407_ads1299_sdk_context_t *ctx = (apm32f407_ads1299_sdk_context_t *)user;
    apm32f407_board_resource_t raw = APM32F407_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return;
    }
    ads1299_board_gpio_write(raw, level ? 1 : 0);
}

static int sdk_pin_read(void *user, ads1299_platform_pin_t pin)
{
    apm32f407_ads1299_sdk_context_t *ctx = (apm32f407_ads1299_sdk_context_t *)user;
    apm32f407_board_resource_t raw = APM32F407_BOARD_RESOURCE_UNASSIGNED;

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

int apm32f407_ads1299_sdk_make_hal(
    const apm32f407_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    if (cfg == NULL || out_hal == NULL ||
        !apm32f407_ads1299_board_config_is_complete(cfg)) {
        return APM32F407_ADS1299_BIND_ERR_CONFIG;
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
    return APM32F407_ADS1299_BIND_OK;
}

#endif /* APM32F407_ADS1299_ENABLE_APM32_SDK_ADAPTER */
