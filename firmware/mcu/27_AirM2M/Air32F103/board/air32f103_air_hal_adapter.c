/*
 * Optional AirM2M Official HAL / SDK adapter for Air32F103.
 *
 * This translation unit is intentionally opt-in. Define AIR32F103_ADS1299_ENABLE_AIRM2M_HAL_ADAPTER=1 inside
 * a real AirM2M Official HAL / SDK project after assigning board resources in
 * board/board_ads1299_config.h. Generic host builds leave it disabled so
 * host tests stay independent of vendor headers.
 *
 * Transport invariants: SPI Master/Controller, Mode 1 (CPOL=0, CPHA=1),
 * 8-bit transfers, MSB-first, software-owned CS. ADS1299 register and frame
 * protocol logic remains exclusively in firmware/core_driver/ads1299.
 */

#include "board_ads1299_binding.h"

#if defined(AIR32F103_ADS1299_ENABLE_AIRM2M_HAL_ADAPTER)

#include <stddef.h>
#include <stdint.h>

#include "air_board_hal.h"

extern SPI_HandleTypeDef *ads1299_board_get_spi(int32_t instance);
extern void ads1299_board_gpio_write(int32_t pin_id, int level);
extern int ads1299_board_gpio_read(int32_t pin_id);
extern void ads1299_board_delay_us(uint32_t us);

typedef struct {
    SPI_HandleTypeDef *hspi;
    air32f103_ads1299_board_config_t cfg;
} air32f103_ads1299_sdk_context_t;

static air32f103_ads1299_sdk_context_t g_ctx;

static int resolve_board_pin(const air32f103_ads1299_board_config_t *cfg,
                             ads1299_platform_pin_t pin,
                             air32f103_board_resource_t *out_raw)
{
    air32f103_board_resource_t raw = AIR32F103_BOARD_RESOURCE_UNASSIGNED;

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
    if (raw == AIR32F103_BOARD_RESOURCE_UNASSIGNED) {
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
    air32f103_ads1299_sdk_context_t *ctx = (air32f103_ads1299_sdk_context_t *)user;
    if (ctx == NULL || len == 0u || (tx == NULL && rx == NULL)) {
        return -1;
    }
    if (ctx->hspi == NULL) {
        return -1;
    }
    HAL_StatusTypeDef st;
    if (tx != NULL && rx != NULL) {
        st = HAL_SPI_TransmitReceive(ctx->hspi, (uint8_t *)tx, rx, (uint16_t)len, 100u);
    } else if (tx != NULL) {
        st = HAL_SPI_Transmit(ctx->hspi, (uint8_t *)tx, (uint16_t)len, 100u);
    } else if (rx != NULL) {
        st = HAL_SPI_Receive(ctx->hspi, rx, (uint16_t)len, 100u);
    } else {
        return -1;
    }
    return (st == HAL_OK) ? 0 : -1;
}

static void sdk_pin_write(void *user, ads1299_platform_pin_t pin, int level)
{
    air32f103_ads1299_sdk_context_t *ctx = (air32f103_ads1299_sdk_context_t *)user;
    air32f103_board_resource_t raw = AIR32F103_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return;
    }
    ads1299_board_gpio_write(raw, level ? 1 : 0);
}

static int sdk_pin_read(void *user, ads1299_platform_pin_t pin)
{
    air32f103_ads1299_sdk_context_t *ctx = (air32f103_ads1299_sdk_context_t *)user;
    air32f103_board_resource_t raw = AIR32F103_BOARD_RESOURCE_UNASSIGNED;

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

int air32f103_ads1299_sdk_make_hal(
    const air32f103_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    if (cfg == NULL || out_hal == NULL ||
        !air32f103_ads1299_board_config_is_complete(cfg)) {
        return AIR32F103_ADS1299_BIND_ERR_CONFIG;
    }

    g_ctx.cfg = *cfg;
    g_ctx.hspi = ads1299_board_get_spi(cfg->spi_instance);
    if (g_ctx.hspi == NULL) {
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
    return AIR32F103_ADS1299_BIND_OK;
}

#endif /* AIR32F103_ADS1299_ENABLE_AIRM2M_HAL_ADAPTER */
