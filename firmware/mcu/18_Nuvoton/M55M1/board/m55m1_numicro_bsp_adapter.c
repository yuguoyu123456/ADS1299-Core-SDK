/*
 * Optional Nuvoton NuMicro BSP adapter for M55M1.
 *
 * This translation unit is intentionally opt-in. Define M55M1_ADS1299_ENABLE_NUMICRO_BSP_ADAPTER=1 inside
 * a real Nuvoton NuMicro BSP project after assigning board resources in
 * board/board_ads1299_config.h. Generic host builds leave it disabled so
 * host tests stay independent of vendor headers.
 *
 * Transport invariants: SPI Master/Controller, Mode 1 (CPOL=0, CPHA=1),
 * 8-bit transfers, MSB-first, software-owned CS. ADS1299 register and frame
 * protocol logic remains exclusively in firmware/core_driver/ads1299.
 */

#include "board_ads1299_binding.h"

#if defined(M55M1_ADS1299_ENABLE_NUMICRO_BSP_ADAPTER)

#include <stddef.h>
#include <stdint.h>

#include "NuMicro.h"

extern SPI_T *ads1299_board_get_spi(int32_t instance);
extern void ads1299_board_gpio_write(int32_t pin_id, int level);
extern int ads1299_board_gpio_read(int32_t pin_id);

typedef struct {
    SPI_T *spi;
    m55m1_ads1299_board_config_t cfg;
} m55m1_ads1299_sdk_context_t;

static m55m1_ads1299_sdk_context_t g_ctx;

static int resolve_board_pin(const m55m1_ads1299_board_config_t *cfg,
                             ads1299_platform_pin_t pin,
                             m55m1_board_resource_t *out_raw)
{
    m55m1_board_resource_t raw = M55M1_BOARD_RESOURCE_UNASSIGNED;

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
    if (raw == M55M1_BOARD_RESOURCE_UNASSIGNED) {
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
    m55m1_ads1299_sdk_context_t *ctx = (m55m1_ads1299_sdk_context_t *)user;
    if (ctx == NULL || len == 0u || (tx == NULL && rx == NULL)) {
        return -1;
    }
    if (ctx->spi == NULL) {
        return -1;
    }
    for (size_t i = 0u; i < len; ++i) {
        uint8_t out_b = (tx != NULL) ? tx[i] : 0x00u;
        while (SPI_GET_TX_FIFO_FULL_FLAG(ctx->spi)) {}
        SPI_WRITE_TX(ctx->spi, out_b);
        while (SPI_GET_RX_FIFO_EMPTY_FLAG(ctx->spi)) {}
        uint8_t in_b = (uint8_t)SPI_READ_RX(ctx->spi);
        if (rx != NULL) {
            rx[i] = in_b;
        }
    }
    while (SPI_IS_BUSY(ctx->spi)) {}
    return 0;
}

static void sdk_pin_write(void *user, ads1299_platform_pin_t pin, int level)
{
    m55m1_ads1299_sdk_context_t *ctx = (m55m1_ads1299_sdk_context_t *)user;
    m55m1_board_resource_t raw = M55M1_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return;
    }
    ads1299_board_gpio_write(raw, level ? 1 : 0);
}

static int sdk_pin_read(void *user, ads1299_platform_pin_t pin)
{
    m55m1_ads1299_sdk_context_t *ctx = (m55m1_ads1299_sdk_context_t *)user;
    m55m1_board_resource_t raw = M55M1_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return 1;
    }
    return ads1299_board_gpio_read(raw) ? 1 : 0;
}

static void sdk_delay_us(void *user, uint32_t delay_us)
{
    (void)user;
    CLK_SysTickDelay(delay_us);
}

int m55m1_ads1299_sdk_make_hal(
    const m55m1_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    if (cfg == NULL || out_hal == NULL ||
        !m55m1_ads1299_board_config_is_complete(cfg)) {
        return M55M1_ADS1299_BIND_ERR_CONFIG;
    }

    g_ctx.cfg = *cfg;
    g_ctx.spi = ads1299_board_get_spi(cfg->spi_instance);
    if (g_ctx.spi == NULL) {
        return -3;
    }
    SPI_Open(g_ctx.spi, SPI_MASTER, SPI_MODE_1, 8u, cfg->spi_hz);
    SPI_DisableAutoSS(g_ctx.spi);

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
    return M55M1_ADS1299_BIND_OK;
}

#endif /* M55M1_ADS1299_ENABLE_NUMICRO_BSP_ADAPTER */
