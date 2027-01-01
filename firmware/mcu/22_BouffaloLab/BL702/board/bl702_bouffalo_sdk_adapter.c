/*
 * Optional Bouffalo SDK adapter for BL702.
 *
 * This translation unit is intentionally opt-in. Define BL702_ADS1299_ENABLE_BOUFFALO_SDK_ADAPTER=1 inside
 * a real Bouffalo SDK project after assigning board resources in
 * board/board_ads1299_config.h. Generic host builds leave it disabled so
 * host tests stay independent of vendor headers.
 *
 * Transport invariants: SPI Master/Controller, Mode 1 (CPOL=0, CPHA=1),
 * 8-bit transfers, MSB-first, software-owned CS. ADS1299 register and frame
 * protocol logic remains exclusively in firmware/core_driver/ads1299.
 */

#include "board_ads1299_binding.h"

#if defined(BL702_ADS1299_ENABLE_BOUFFALO_SDK_ADAPTER)

#include <stddef.h>
#include <stdint.h>

#include "bflb_spi.h"
#include "bflb_gpio.h"
#include "bflb_mtimer.h"

extern struct bflb_device_s *ads1299_board_get_spi(int32_t instance);
extern struct bflb_device_s *ads1299_board_get_gpio_dev(void);

typedef struct {
    struct bflb_device_s *spi;
    struct bflb_device_s *gpio;
    bl702_ads1299_board_config_t cfg;
} bl702_ads1299_sdk_context_t;

static bl702_ads1299_sdk_context_t g_ctx;

static int resolve_board_pin(const bl702_ads1299_board_config_t *cfg,
                             ads1299_platform_pin_t pin,
                             bl702_board_resource_t *out_raw)
{
    bl702_board_resource_t raw = BL702_BOARD_RESOURCE_UNASSIGNED;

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
    if (raw == BL702_BOARD_RESOURCE_UNASSIGNED) {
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
    bl702_ads1299_sdk_context_t *ctx = (bl702_ads1299_sdk_context_t *)user;
    if (ctx == NULL || len == 0u || (tx == NULL && rx == NULL)) {
        return -1;
    }
    if (ctx->spi == NULL) {
        return -1;
    }
    return (bflb_spi_poll_exchange(ctx->spi, tx, rx, len) == 0) ? 0 : -1;
}

static void sdk_pin_write(void *user, ads1299_platform_pin_t pin, int level)
{
    bl702_ads1299_sdk_context_t *ctx = (bl702_ads1299_sdk_context_t *)user;
    bl702_board_resource_t raw = BL702_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return;
    }
    if (ctx->gpio == NULL) {
        return;
    }
    if (level) {
        bflb_gpio_set(ctx->gpio, (uint8_t)raw);
    } else {
        bflb_gpio_reset(ctx->gpio, (uint8_t)raw);
    }
}

static int sdk_pin_read(void *user, ads1299_platform_pin_t pin)
{
    bl702_ads1299_sdk_context_t *ctx = (bl702_ads1299_sdk_context_t *)user;
    bl702_board_resource_t raw = BL702_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return 1;
    }
    if (ctx->gpio == NULL) {
        return 1;
    }
    return bflb_gpio_read(ctx->gpio, (uint8_t)raw) ? 1 : 0;
}

static void sdk_delay_us(void *user, uint32_t delay_us)
{
    (void)user;
    bflb_mtimer_delay_us(delay_us);
}

int bl702_ads1299_sdk_make_hal(
    const bl702_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    if (cfg == NULL || out_hal == NULL ||
        !bl702_ads1299_board_config_is_complete(cfg)) {
        return BL702_ADS1299_BIND_ERR_CONFIG;
    }

    g_ctx.cfg = *cfg;
    struct bflb_spi_config_s spi_cfg;
    g_ctx.spi = ads1299_board_get_spi(cfg->spi_instance);
    g_ctx.gpio = ads1299_board_get_gpio_dev();
    if (g_ctx.spi == NULL || g_ctx.gpio == NULL) {
        return -3;
    }
    spi_cfg.freq = cfg->spi_hz;
    spi_cfg.role = SPI_ROLE_MASTER;
    spi_cfg.mode = SPI_MODE1;
    spi_cfg.data_width = SPI_DATA_WIDTH_8BIT;
    spi_cfg.bit_order = SPI_BIT_MSB;
    spi_cfg.byte_order = SPI_BYTE_LSB;
    spi_cfg.tx_fifo_threshold = 0u;
    spi_cfg.rx_fifo_threshold = 0u;
    bflb_spi_init(g_ctx.spi, &spi_cfg);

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
    return BL702_ADS1299_BIND_OK;
}

#endif /* BL702_ADS1299_ENABLE_BOUFFALO_SDK_ADAPTER */
