/*
 * Optional ARM CMSIS-Driver SPI adapter for ARM_CortexM0Plus_Generic.
 *
 * This translation unit is intentionally opt-in. Define ARM_CORTEXM0PLUS_GENERIC_ADS1299_ENABLE_CMSIS_DRIVER_ADAPTER=1 inside
 * a real ARM CMSIS-Driver SPI project after assigning board resources in
 * board/board_ads1299_config.h. Generic host builds leave it disabled so
 * host tests stay independent of vendor headers.
 *
 * Transport invariants: SPI Master/Controller, Mode 1 (CPOL=0, CPHA=1),
 * 8-bit transfers, MSB-first, software-owned CS. ADS1299 register and frame
 * protocol logic remains exclusively in firmware/core_driver/ads1299.
 */

#include "board_ads1299_binding.h"

#if defined(ARM_CORTEXM0PLUS_GENERIC_ADS1299_ENABLE_CMSIS_DRIVER_ADAPTER)

#include <stddef.h>
#include <stdint.h>

#include "Driver_SPI.h"

extern ARM_DRIVER_SPI *ads1299_board_get_cmsis_spi(int32_t instance);
extern void ads1299_board_gpio_write(int32_t pin_id, int level);
extern int ads1299_board_gpio_read(int32_t pin_id);
extern void ads1299_board_delay_us(uint32_t us);

typedef struct {
    ARM_DRIVER_SPI *drv;
    arm_cortexm0plus_generic_ads1299_board_config_t cfg;
} arm_cortexm0plus_generic_ads1299_sdk_context_t;

static arm_cortexm0plus_generic_ads1299_sdk_context_t g_ctx;

static int resolve_board_pin(const arm_cortexm0plus_generic_ads1299_board_config_t *cfg,
                             ads1299_platform_pin_t pin,
                             arm_cortexm0plus_generic_board_resource_t *out_raw)
{
    arm_cortexm0plus_generic_board_resource_t raw = ARM_CORTEXM0PLUS_GENERIC_BOARD_RESOURCE_UNASSIGNED;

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
    if (raw == ARM_CORTEXM0PLUS_GENERIC_BOARD_RESOURCE_UNASSIGNED) {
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
    arm_cortexm0plus_generic_ads1299_sdk_context_t *ctx = (arm_cortexm0plus_generic_ads1299_sdk_context_t *)user;
    if (ctx == NULL || len == 0u || (tx == NULL && rx == NULL)) {
        return -1;
    }
    if (ctx->drv == NULL) {
        return -1;
    }
    int32_t st;
    if (tx != NULL && rx != NULL) {
        st = ctx->drv->Transfer(tx, rx, (uint32_t)len);
    } else if (tx != NULL) {
        st = ctx->drv->Send(tx, (uint32_t)len);
    } else if (rx != NULL) {
        st = ctx->drv->Receive(rx, (uint32_t)len);
    } else {
        return -1;
    }
    if (st != ARM_DRIVER_OK) {
        return -1;
    }
    while (ctx->drv->GetStatus().busy) {}
    return 0;
}

static void sdk_pin_write(void *user, ads1299_platform_pin_t pin, int level)
{
    arm_cortexm0plus_generic_ads1299_sdk_context_t *ctx = (arm_cortexm0plus_generic_ads1299_sdk_context_t *)user;
    arm_cortexm0plus_generic_board_resource_t raw = ARM_CORTEXM0PLUS_GENERIC_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return;
    }
    ads1299_board_gpio_write(raw, level ? 1 : 0);
}

static int sdk_pin_read(void *user, ads1299_platform_pin_t pin)
{
    arm_cortexm0plus_generic_ads1299_sdk_context_t *ctx = (arm_cortexm0plus_generic_ads1299_sdk_context_t *)user;
    arm_cortexm0plus_generic_board_resource_t raw = ARM_CORTEXM0PLUS_GENERIC_BOARD_RESOURCE_UNASSIGNED;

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

int arm_cortexm0plus_generic_ads1299_sdk_make_hal(
    const arm_cortexm0plus_generic_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    if (cfg == NULL || out_hal == NULL ||
        !arm_cortexm0plus_generic_ads1299_board_config_is_complete(cfg)) {
        return ARM_CORTEXM0PLUS_GENERIC_ADS1299_BIND_ERR_CONFIG;
    }

    g_ctx.cfg = *cfg;
    g_ctx.drv = ads1299_board_get_cmsis_spi(cfg->spi_instance);
    if (g_ctx.drv == NULL) {
        return -3;
    }
    if (g_ctx.drv->Initialize(NULL) != ARM_DRIVER_OK ||
        g_ctx.drv->PowerControl(ARM_POWER_FULL) != ARM_DRIVER_OK ||
        g_ctx.drv->Control(ARM_SPI_MODE_MASTER | ARM_SPI_CPOL0_CPHA1 |
                           ARM_SPI_MSB_LSB | ARM_SPI_SS_MASTER_UNUSED |
                           ARM_SPI_DATA_BITS(8), cfg->spi_hz) != ARM_DRIVER_OK) {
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
    return ARM_CORTEXM0PLUS_GENERIC_ADS1299_BIND_OK;
}

#endif /* ARM_CORTEXM0PLUS_GENERIC_ADS1299_ENABLE_CMSIS_DRIVER_ADAPTER */
