/*
 * Optional TI SimpleLink / TI Drivers adapter for CC2745R10.
 *
 * This translation unit is intentionally opt-in. Define CC2745R10_ADS1299_ENABLE_SIMPLELINK_ADAPTER=1 inside
 * a real TI SimpleLink / TI Drivers project after assigning board resources in
 * board/board_ads1299_config.h. Generic host builds leave it disabled so
 * host tests stay independent of vendor headers.
 *
 * Transport invariants: SPI Master/Controller, Mode 1 (CPOL=0, CPHA=1),
 * 8-bit transfers, MSB-first, software-owned CS. ADS1299 register and frame
 * protocol logic remains exclusively in firmware/core_driver/ads1299.
 */

#include "board_ads1299_binding.h"

#if defined(CC2745R10_ADS1299_ENABLE_SIMPLELINK_ADAPTER)

#include <stddef.h>
#include <stdint.h>

#include <ti/drivers/GPIO.h>
#include <ti/drivers/SPI.h>
#include <ti/drivers/dpl/ClockP.h>
#include "ti_drivers_config.h"

typedef struct {
    SPI_Handle spi;
    cc2745r10_ads1299_board_config_t cfg;
} cc2745r10_ads1299_sdk_context_t;

static cc2745r10_ads1299_sdk_context_t g_ctx;

static int resolve_board_pin(const cc2745r10_ads1299_board_config_t *cfg,
                             ads1299_platform_pin_t pin,
                             cc2745r10_board_resource_t *out_raw)
{
    cc2745r10_board_resource_t raw = CC2745R10_BOARD_RESOURCE_UNASSIGNED;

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
    if (raw == CC2745R10_BOARD_RESOURCE_UNASSIGNED) {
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
    cc2745r10_ads1299_sdk_context_t *ctx = (cc2745r10_ads1299_sdk_context_t *)user;
    if (ctx == NULL || len == 0u || (tx == NULL && rx == NULL)) {
        return -1;
    }
    SPI_Transaction transaction;
    if (ctx->spi == NULL) {
        return -1;
    }
    SPI_Transaction_init(&transaction);
    transaction.count = len;
    transaction.txBuf = (void *)tx;
    transaction.rxBuf = rx;
    return SPI_transfer(ctx->spi, &transaction) ? 0 : -1;
}

static void sdk_pin_write(void *user, ads1299_platform_pin_t pin, int level)
{
    cc2745r10_ads1299_sdk_context_t *ctx = (cc2745r10_ads1299_sdk_context_t *)user;
    cc2745r10_board_resource_t raw = CC2745R10_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return;
    }
    GPIO_write((uint_least8_t)raw, level ? 1u : 0u);
}

static int sdk_pin_read(void *user, ads1299_platform_pin_t pin)
{
    cc2745r10_ads1299_sdk_context_t *ctx = (cc2745r10_ads1299_sdk_context_t *)user;
    cc2745r10_board_resource_t raw = CC2745R10_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return 1;
    }
    return GPIO_read((uint_least8_t)raw) ? 1 : 0;
}

static void sdk_delay_us(void *user, uint32_t delay_us)
{
    (void)user;
    ClockP_usleep(delay_us);
}

int cc2745r10_ads1299_sdk_make_hal(
    const cc2745r10_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    if (cfg == NULL || out_hal == NULL ||
        !cc2745r10_ads1299_board_config_is_complete(cfg)) {
        return CC2745R10_ADS1299_BIND_ERR_CONFIG;
    }

    g_ctx.cfg = *cfg;
    SPI_Params params;
    SPI_init();
    GPIO_init();
    SPI_Params_init(&params);
    params.bitRate = cfg->spi_hz;
    params.frameFormat = SPI_POL0_PHA1;
    params.mode = SPI_CONTROLLER;
    params.transferMode = SPI_MODE_BLOCKING;
    g_ctx.spi = SPI_open((uint_least8_t)cfg->spi_instance, &params);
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
    return CC2745R10_ADS1299_BIND_OK;
}

#endif /* CC2745R10_ADS1299_ENABLE_SIMPLELINK_ADAPTER */
