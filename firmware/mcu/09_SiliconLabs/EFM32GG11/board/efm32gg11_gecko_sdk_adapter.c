/*
 * Optional Silicon Labs Gecko / Simplicity SDK adapter for EFM32GG11.
 *
 * This translation unit is intentionally opt-in. Define EFM32GG11_ADS1299_ENABLE_GECKO_SDK_ADAPTER=1 inside
 * a real Silicon Labs Gecko / Simplicity SDK project after assigning board resources in
 * board/board_ads1299_config.h. Generic host builds leave it disabled so
 * host tests stay independent of vendor headers.
 *
 * Transport invariants: SPI Master/Controller, Mode 1 (CPOL=0, CPHA=1),
 * 8-bit transfers, MSB-first, software-owned CS. ADS1299 register and frame
 * protocol logic remains exclusively in firmware/core_driver/ads1299.
 */

#include "board_ads1299_binding.h"

#if defined(EFM32GG11_ADS1299_ENABLE_GECKO_SDK_ADAPTER)

#include <stddef.h>
#include <stdint.h>

#include "spidrv.h"
#include "em_gpio.h"
#include "sl_udelay.h"

extern SPIDRV_Handle_t ads1299_board_get_spidrv(int32_t instance);

typedef struct {
    SPIDRV_Handle_t handle;
    efm32gg11_ads1299_board_config_t cfg;
} efm32gg11_ads1299_sdk_context_t;

static efm32gg11_ads1299_sdk_context_t g_ctx;

static int resolve_board_pin(const efm32gg11_ads1299_board_config_t *cfg,
                             ads1299_platform_pin_t pin,
                             efm32gg11_board_resource_t *out_raw)
{
    efm32gg11_board_resource_t raw = EFM32GG11_BOARD_RESOURCE_UNASSIGNED;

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
    if (raw == EFM32GG11_BOARD_RESOURCE_UNASSIGNED) {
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
    efm32gg11_ads1299_sdk_context_t *ctx = (efm32gg11_ads1299_sdk_context_t *)user;
    if (ctx == NULL || len == 0u || (tx == NULL && rx == NULL)) {
        return -1;
    }
    if (ctx->handle == NULL) {
        return -1;
    }
    Ecode_t st;
    if (tx != NULL && rx != NULL) {
        st = SPIDRV_MTransferB(ctx->handle, tx, rx, (int)len);
    } else if (tx != NULL) {
        st = SPIDRV_MTransmitB(ctx->handle, tx, (int)len);
    } else if (rx != NULL) {
        st = SPIDRV_MReceiveB(ctx->handle, rx, (int)len);
    } else {
        return -1;
    }
    return (st == ECODE_EMDRV_SPIDRV_OK) ? 0 : -1;
}

static void sdk_pin_write(void *user, ads1299_platform_pin_t pin, int level)
{
    efm32gg11_ads1299_sdk_context_t *ctx = (efm32gg11_ads1299_sdk_context_t *)user;
    efm32gg11_board_resource_t raw = EFM32GG11_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return;
    }
    GPIO_Port_TypeDef port = (GPIO_Port_TypeDef)((uint32_t)raw >> 8);
    unsigned int pin_n = (unsigned int)((uint32_t)raw & 0xFFu);
    if (level) {
        GPIO_PinOutSet(port, pin_n);
    } else {
        GPIO_PinOutClear(port, pin_n);
    }
}

static int sdk_pin_read(void *user, ads1299_platform_pin_t pin)
{
    efm32gg11_ads1299_sdk_context_t *ctx = (efm32gg11_ads1299_sdk_context_t *)user;
    efm32gg11_board_resource_t raw = EFM32GG11_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return 1;
    }
    GPIO_Port_TypeDef port = (GPIO_Port_TypeDef)((uint32_t)raw >> 8);
    unsigned int pin_n = (unsigned int)((uint32_t)raw & 0xFFu);
    return GPIO_PinInGet(port, pin_n) ? 1 : 0;
}

static void sdk_delay_us(void *user, uint32_t delay_us)
{
    (void)user;
    sl_udelay_wait(delay_us);
}

int efm32gg11_ads1299_sdk_make_hal(
    const efm32gg11_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    if (cfg == NULL || out_hal == NULL ||
        !efm32gg11_ads1299_board_config_is_complete(cfg)) {
        return EFM32GG11_ADS1299_BIND_ERR_CONFIG;
    }

    g_ctx.cfg = *cfg;
    g_ctx.handle = ads1299_board_get_spidrv(cfg->spi_instance);
    if (g_ctx.handle == NULL) {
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
    return EFM32GG11_ADS1299_BIND_OK;
}

#endif /* EFM32GG11_ADS1299_ENABLE_GECKO_SDK_ADAPTER */
