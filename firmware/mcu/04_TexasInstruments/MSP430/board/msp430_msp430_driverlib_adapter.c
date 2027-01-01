/*
 * Optional TI MSP430Ware DriverLib adapter for MSP430.
 *
 * This translation unit is intentionally opt-in. Define MSP430_ADS1299_ENABLE_MSP430_DRIVERLIB_ADAPTER=1 inside
 * a real TI MSP430Ware DriverLib project after assigning board resources in
 * board/board_ads1299_config.h. Generic host builds leave it disabled so
 * host tests stay independent of vendor headers.
 *
 * Transport invariants: SPI Master/Controller, Mode 1 (CPOL=0, CPHA=1),
 * 8-bit transfers, MSB-first, software-owned CS. ADS1299 register and frame
 * protocol logic remains exclusively in firmware/core_driver/ads1299.
 */

#include "board_ads1299_binding.h"

#if defined(MSP430_ADS1299_ENABLE_MSP430_DRIVERLIB_ADAPTER)

#include <stddef.h>
#include <stdint.h>

#include "driverlib.h"

extern uint16_t ads1299_board_get_eusci_base(int32_t instance);
extern void ads1299_board_gpio_write(int32_t pin_id, int level);
extern int ads1299_board_gpio_read(int32_t pin_id);

typedef struct {
    uint16_t eusci_base;
    msp430_ads1299_board_config_t cfg;
} msp430_ads1299_sdk_context_t;

static msp430_ads1299_sdk_context_t g_ctx;

static int resolve_board_pin(const msp430_ads1299_board_config_t *cfg,
                             ads1299_platform_pin_t pin,
                             msp430_board_resource_t *out_raw)
{
    msp430_board_resource_t raw = MSP430_BOARD_RESOURCE_UNASSIGNED;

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
    if (raw == MSP430_BOARD_RESOURCE_UNASSIGNED) {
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
    msp430_ads1299_sdk_context_t *ctx = (msp430_ads1299_sdk_context_t *)user;
    if (ctx == NULL || len == 0u || (tx == NULL && rx == NULL)) {
        return -1;
    }
    if (ctx->eusci_base == 0u) {
        return -1;
    }
    for (size_t i = 0u; i < len; ++i) {
        uint8_t out_b = (tx != NULL) ? tx[i] : 0x00u;
        while (!EUSCI_B_SPI_getInterruptStatus(ctx->eusci_base, EUSCI_B_SPI_TRANSMIT_INTERRUPT)) {}
        EUSCI_B_SPI_transmitData(ctx->eusci_base, out_b);
        while (!EUSCI_B_SPI_getInterruptStatus(ctx->eusci_base, EUSCI_B_SPI_RECEIVE_INTERRUPT)) {}
        uint8_t in_b = EUSCI_B_SPI_receiveData(ctx->eusci_base);
        if (rx != NULL) {
            rx[i] = in_b;
        }
    }
    while (EUSCI_B_SPI_isBusy(ctx->eusci_base)) {}
    return 0;
}

static void sdk_pin_write(void *user, ads1299_platform_pin_t pin, int level)
{
    msp430_ads1299_sdk_context_t *ctx = (msp430_ads1299_sdk_context_t *)user;
    msp430_board_resource_t raw = MSP430_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return;
    }
    ads1299_board_gpio_write(raw, level ? 1 : 0);
}

static int sdk_pin_read(void *user, ads1299_platform_pin_t pin)
{
    msp430_ads1299_sdk_context_t *ctx = (msp430_ads1299_sdk_context_t *)user;
    msp430_board_resource_t raw = MSP430_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return 1;
    }
    return ads1299_board_gpio_read(raw) ? 1 : 0;
}

static void sdk_delay_us(void *user, uint32_t delay_us)
{
    (void)user;
    while (delay_us-- != 0u) {
        __delay_cycles(8); /* Calibrate against board MCLK in MHz. */
    }
}

int msp430_ads1299_sdk_make_hal(
    const msp430_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    if (cfg == NULL || out_hal == NULL ||
        !msp430_ads1299_board_config_is_complete(cfg)) {
        return MSP430_ADS1299_BIND_ERR_CONFIG;
    }

    g_ctx.cfg = *cfg;
    g_ctx.eusci_base = ads1299_board_get_eusci_base(cfg->spi_instance);
    if (g_ctx.eusci_base == 0u) {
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
    return MSP430_ADS1299_BIND_OK;
}

#endif /* MSP430_ADS1299_ENABLE_MSP430_DRIVERLIB_ADAPTER */
