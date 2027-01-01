/*
 * Optional TI TivaWare Peripheral Driver Library adapter for TM4C123GH6PM.
 *
 * This translation unit is intentionally opt-in. Define TM4C123GH6PM_ADS1299_ENABLE_TIVAWARE_ADAPTER=1 inside
 * a real TI TivaWare Peripheral Driver Library project after assigning board resources in
 * board/board_ads1299_config.h. Generic host builds leave it disabled so
 * host tests stay independent of vendor headers.
 *
 * Transport invariants: SPI Master/Controller, Mode 1 (CPOL=0, CPHA=1),
 * 8-bit transfers, MSB-first, software-owned CS. ADS1299 register and frame
 * protocol logic remains exclusively in firmware/core_driver/ads1299.
 */

#include "board_ads1299_binding.h"

#if defined(TM4C123GH6PM_ADS1299_ENABLE_TIVAWARE_ADAPTER)

#include <stddef.h>
#include <stdint.h>

#include <stdbool.h>
#include "driverlib/ssi.h"
#include "driverlib/gpio.h"
#include "driverlib/sysctl.h"

extern uint32_t ads1299_board_get_ssi_base(int32_t instance);
extern void ads1299_board_gpio_write(int32_t pin_id, int level);
extern int ads1299_board_gpio_read(int32_t pin_id);

typedef struct {
    uint32_t ssi_base;
    tm4c123gh6pm_ads1299_board_config_t cfg;
} tm4c123gh6pm_ads1299_sdk_context_t;

static tm4c123gh6pm_ads1299_sdk_context_t g_ctx;

static int resolve_board_pin(const tm4c123gh6pm_ads1299_board_config_t *cfg,
                             ads1299_platform_pin_t pin,
                             tm4c123gh6pm_board_resource_t *out_raw)
{
    tm4c123gh6pm_board_resource_t raw = TM4C123GH6PM_BOARD_RESOURCE_UNASSIGNED;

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
    if (raw == TM4C123GH6PM_BOARD_RESOURCE_UNASSIGNED) {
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
    tm4c123gh6pm_ads1299_sdk_context_t *ctx = (tm4c123gh6pm_ads1299_sdk_context_t *)user;
    if (ctx == NULL || len == 0u || (tx == NULL && rx == NULL)) {
        return -1;
    }
    if (ctx->ssi_base == 0u) {
        return -1;
    }
    for (size_t i = 0u; i < len; ++i) {
        uint32_t out_b = (tx != NULL) ? (uint32_t)tx[i] : 0u;
        uint32_t in_b = 0u;
        SSIDataPut(ctx->ssi_base, out_b);
        SSIDataGet(ctx->ssi_base, &in_b);
        if (rx != NULL) {
            rx[i] = (uint8_t)(in_b & 0xFFu);
        }
    }
    while (SSIBusy(ctx->ssi_base)) {}
    return 0;
}

static void sdk_pin_write(void *user, ads1299_platform_pin_t pin, int level)
{
    tm4c123gh6pm_ads1299_sdk_context_t *ctx = (tm4c123gh6pm_ads1299_sdk_context_t *)user;
    tm4c123gh6pm_board_resource_t raw = TM4C123GH6PM_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return;
    }
    ads1299_board_gpio_write(raw, level ? 1 : 0);
}

static int sdk_pin_read(void *user, ads1299_platform_pin_t pin)
{
    tm4c123gh6pm_ads1299_sdk_context_t *ctx = (tm4c123gh6pm_ads1299_sdk_context_t *)user;
    tm4c123gh6pm_board_resource_t raw = TM4C123GH6PM_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return 1;
    }
    return ads1299_board_gpio_read(raw) ? 1 : 0;
}

static void sdk_delay_us(void *user, uint32_t delay_us)
{
    (void)user;
    uint32_t loops = (SysCtlClockGet() / 3000000u) * delay_us;
    if (loops == 0u) loops = 1u;
    SysCtlDelay(loops);
}

int tm4c123gh6pm_ads1299_sdk_make_hal(
    const tm4c123gh6pm_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    if (cfg == NULL || out_hal == NULL ||
        !tm4c123gh6pm_ads1299_board_config_is_complete(cfg)) {
        return TM4C123GH6PM_ADS1299_BIND_ERR_CONFIG;
    }

    g_ctx.cfg = *cfg;
    g_ctx.ssi_base = ads1299_board_get_ssi_base(cfg->spi_instance);
    if (g_ctx.ssi_base == 0u) {
        return -3;
    }
    SSIDisable(g_ctx.ssi_base);
    SSIConfigSetExpClk(g_ctx.ssi_base, SysCtlClockGet(),
                       SSI_FRF_MOTO_MODE_1, SSI_MODE_MASTER,
                       cfg->spi_hz, 8u);
    SSIEnable(g_ctx.ssi_base);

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
    return TM4C123GH6PM_ADS1299_BIND_OK;
}

#endif /* TM4C123GH6PM_ADS1299_ENABLE_TIVAWARE_ADAPTER */
