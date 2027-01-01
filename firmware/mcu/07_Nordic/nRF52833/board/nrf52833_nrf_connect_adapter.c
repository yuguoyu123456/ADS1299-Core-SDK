/*
 * Optional Nordic nRF Connect SDK (Zephyr) adapter for nRF52833.
 *
 * This translation unit is intentionally opt-in. Define NRF52833_ADS1299_ENABLE_NRF_CONNECT_ADAPTER=1 inside
 * a real Nordic nRF Connect SDK (Zephyr) project after assigning board resources in
 * board/board_ads1299_config.h. Generic host builds leave it disabled so
 * host tests stay independent of vendor headers.
 *
 * Transport invariants: SPI Master/Controller, Mode 1 (CPOL=0, CPHA=1),
 * 8-bit transfers, MSB-first, software-owned CS. ADS1299 register and frame
 * protocol logic remains exclusively in firmware/core_driver/ads1299.
 */

#include "board_ads1299_binding.h"

#if defined(NRF52833_ADS1299_ENABLE_NRF_CONNECT_ADAPTER)

#include <stddef.h>
#include <stdint.h>

#include <zephyr/kernel.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/drivers/gpio.h>

extern const struct spi_dt_spec *ads1299_board_get_spi(int32_t instance);
extern const struct gpio_dt_spec *ads1299_board_get_gpio(int32_t pin_id);

typedef struct {
    const struct spi_dt_spec *spi;
    nrf52833_ads1299_board_config_t cfg;
} nrf52833_ads1299_sdk_context_t;

static nrf52833_ads1299_sdk_context_t g_ctx;

static int resolve_board_pin(const nrf52833_ads1299_board_config_t *cfg,
                             ads1299_platform_pin_t pin,
                             nrf52833_board_resource_t *out_raw)
{
    nrf52833_board_resource_t raw = NRF52833_BOARD_RESOURCE_UNASSIGNED;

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
    if (raw == NRF52833_BOARD_RESOURCE_UNASSIGNED) {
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
    nrf52833_ads1299_sdk_context_t *ctx = (nrf52833_ads1299_sdk_context_t *)user;
    if (ctx == NULL || len == 0u || (tx == NULL && rx == NULL)) {
        return -1;
    }
    if (ctx->spi == NULL || !spi_is_ready_dt(ctx->spi)) {
        return -1;
    }
    struct spi_buf tx_buf = { .buf = (void *)tx, .len = len };
    struct spi_buf rx_buf = { .buf = rx, .len = len };
    struct spi_buf_set tx_set = { .buffers = &tx_buf, .count = (tx != NULL) ? 1u : 0u };
    struct spi_buf_set rx_set = { .buffers = &rx_buf, .count = (rx != NULL) ? 1u : 0u };
    return (spi_transceive_dt(ctx->spi, &tx_set, &rx_set) == 0) ? 0 : -1;
}

static void sdk_pin_write(void *user, ads1299_platform_pin_t pin, int level)
{
    nrf52833_ads1299_sdk_context_t *ctx = (nrf52833_ads1299_sdk_context_t *)user;
    nrf52833_board_resource_t raw = NRF52833_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return;
    }
    const struct gpio_dt_spec *spec = ads1299_board_get_gpio(raw);
    if (spec != NULL) {
        (void)gpio_pin_set_raw(spec->port, spec->pin, level ? 1 : 0);
    }
}

static int sdk_pin_read(void *user, ads1299_platform_pin_t pin)
{
    nrf52833_ads1299_sdk_context_t *ctx = (nrf52833_ads1299_sdk_context_t *)user;
    nrf52833_board_resource_t raw = NRF52833_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return 1;
    }
    const struct gpio_dt_spec *spec = ads1299_board_get_gpio(raw);
    if (spec == NULL) {
        return 1;
    }
    return gpio_pin_get_raw(spec->port, spec->pin) ? 1 : 0;
}

static void sdk_delay_us(void *user, uint32_t delay_us)
{
    (void)user;
    k_busy_wait(delay_us);
}

int nrf52833_ads1299_sdk_make_hal(
    const nrf52833_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    if (cfg == NULL || out_hal == NULL ||
        !nrf52833_ads1299_board_config_is_complete(cfg)) {
        return NRF52833_ADS1299_BIND_ERR_CONFIG;
    }

    g_ctx.cfg = *cfg;
    g_ctx.spi = ads1299_board_get_spi(cfg->spi_instance);
    if (g_ctx.spi == NULL || !spi_is_ready_dt(g_ctx.spi)) {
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
    return NRF52833_ADS1299_BIND_OK;
}

#endif /* NRF52833_ADS1299_ENABLE_NRF_CONNECT_ADAPTER */
