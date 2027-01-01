/*
 * Optional AmbiqSuite SDK adapter for Apollo510.
 *
 * This translation unit is intentionally opt-in. Define APOLLO510_ADS1299_ENABLE_AMBIQSUITE_ADAPTER=1 inside
 * a real AmbiqSuite SDK project after assigning board resources in
 * board/board_ads1299_config.h. Generic host builds leave it disabled so
 * host tests stay independent of vendor headers.
 *
 * Transport invariants: SPI Master/Controller, Mode 1 (CPOL=0, CPHA=1),
 * 8-bit transfers, MSB-first, software-owned CS. ADS1299 register and frame
 * protocol logic remains exclusively in firmware/core_driver/ads1299.
 */

#include "board_ads1299_binding.h"

#if defined(APOLLO510_ADS1299_ENABLE_AMBIQSUITE_ADAPTER)

#include <stddef.h>
#include <stdint.h>

#include "am_mcu_apollo.h"
#include "am_util.h"

typedef struct {
    void *iom_handle;
    apollo510_ads1299_board_config_t cfg;
} apollo510_ads1299_sdk_context_t;

static apollo510_ads1299_sdk_context_t g_ctx;

static int resolve_board_pin(const apollo510_ads1299_board_config_t *cfg,
                             ads1299_platform_pin_t pin,
                             apollo510_board_resource_t *out_raw)
{
    apollo510_board_resource_t raw = APOLLO510_BOARD_RESOURCE_UNASSIGNED;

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
    if (raw == APOLLO510_BOARD_RESOURCE_UNASSIGNED) {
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
    apollo510_ads1299_sdk_context_t *ctx = (apollo510_ads1299_sdk_context_t *)user;
    if (ctx == NULL || len == 0u || (tx == NULL && rx == NULL)) {
        return -1;
    }
    am_hal_iom_transfer_t xfer;
    if (ctx->iom_handle == NULL) {
        return -1;
    }
    xfer.uPeerInfo.ui32SpiChipSelect = 0u;
    xfer.ui32InstrLen = 0u;
    xfer.ui32NumBytes = (uint32_t)len;
    xfer.eDirection = (tx != NULL && rx != NULL) ? AM_HAL_IOM_FULLDUPLEX
                    : (tx != NULL ? AM_HAL_IOM_TX : AM_HAL_IOM_RX);
    xfer.pui32TxBuffer = (uint32_t *)(void *)tx;
    xfer.pui32RxBuffer = (uint32_t *)(void *)rx;
    xfer.bContinue = false;
    xfer.ui8RepeatCount = 0u;
    xfer.ui32PauseCondition = 0u;
    xfer.ui32StatusSetClr = 0u;
    return (am_hal_iom_blocking_transfer(ctx->iom_handle, &xfer) == AM_HAL_STATUS_SUCCESS) ? 0 : -1;
}

static void sdk_pin_write(void *user, ads1299_platform_pin_t pin, int level)
{
    apollo510_ads1299_sdk_context_t *ctx = (apollo510_ads1299_sdk_context_t *)user;
    apollo510_board_resource_t raw = APOLLO510_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return;
    }
    if (level) {
        am_hal_gpio_output_set((uint32_t)raw);
    } else {
        am_hal_gpio_output_clear((uint32_t)raw);
    }
}

static int sdk_pin_read(void *user, ads1299_platform_pin_t pin)
{
    apollo510_ads1299_sdk_context_t *ctx = (apollo510_ads1299_sdk_context_t *)user;
    apollo510_board_resource_t raw = APOLLO510_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return 1;
    }
    uint32_t val = 1u;
    (void)am_hal_gpio_state_read((uint32_t)raw, AM_HAL_GPIO_INPUT_READ, &val);
    return val ? 1 : 0;
}

static void sdk_delay_us(void *user, uint32_t delay_us)
{
    (void)user;
    am_util_delay_us(delay_us);
}

int apollo510_ads1299_sdk_make_hal(
    const apollo510_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    if (cfg == NULL || out_hal == NULL ||
        !apollo510_ads1299_board_config_is_complete(cfg)) {
        return APOLLO510_ADS1299_BIND_ERR_CONFIG;
    }

    g_ctx.cfg = *cfg;
    am_hal_iom_config_t iom_cfg;
    iom_cfg.eInterfaceMode = AM_HAL_IOM_SPI_MODE;
    iom_cfg.ui32ClockFreq = cfg->spi_hz;
    iom_cfg.eSpiMode = AM_HAL_IOM_SPI_MODE_1;
    if (am_hal_iom_initialize((uint32_t)cfg->spi_instance, &g_ctx.iom_handle) != AM_HAL_STATUS_SUCCESS ||
        am_hal_iom_power_ctrl(g_ctx.iom_handle, AM_HAL_SYSCTRL_WAKE, false) != AM_HAL_STATUS_SUCCESS ||
        am_hal_iom_configure(g_ctx.iom_handle, &iom_cfg) != AM_HAL_STATUS_SUCCESS ||
        am_hal_iom_enable(g_ctx.iom_handle) != AM_HAL_STATUS_SUCCESS) {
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
    return APOLLO510_ADS1299_BIND_OK;
}

#endif /* APOLLO510_ADS1299_ENABLE_AMBIQSUITE_ADAPTER */
