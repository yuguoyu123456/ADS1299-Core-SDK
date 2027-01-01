/*
 * Optional STM8 Standard Peripheral Library adapter for STM8.
 *
 * This translation unit is intentionally opt-in. Define STM8_ADS1299_ENABLE_STM8_SPL_ADAPTER=1 inside
 * a real STM8 Standard Peripheral Library project after assigning board resources in
 * board/board_ads1299_config.h. Generic host builds leave it disabled so
 * host tests stay independent of vendor headers.
 *
 * Transport invariants: SPI Master/Controller, Mode 1 (CPOL=0, CPHA=1),
 * 8-bit transfers, MSB-first, software-owned CS. ADS1299 register and frame
 * protocol logic remains exclusively in firmware/core_driver/ads1299.
 */

#include "board_ads1299_binding.h"

#if defined(STM8_ADS1299_ENABLE_STM8_SPL_ADAPTER)

#include <stddef.h>
#include <stdint.h>

#include "stm8s.h"
#include "stm8s_spi.h"
#include "stm8s_gpio.h"

typedef struct {
    uint8_t initialized;
    stm8_ads1299_board_config_t cfg;
} stm8_ads1299_sdk_context_t;

static stm8_ads1299_sdk_context_t g_ctx;

static int resolve_board_pin(const stm8_ads1299_board_config_t *cfg,
                             ads1299_platform_pin_t pin,
                             stm8_board_resource_t *out_raw)
{
    stm8_board_resource_t raw = STM8_BOARD_RESOURCE_UNASSIGNED;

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
    if (raw == STM8_BOARD_RESOURCE_UNASSIGNED) {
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
    stm8_ads1299_sdk_context_t *ctx = (stm8_ads1299_sdk_context_t *)user;
    if (ctx == NULL || len == 0u || (tx == NULL && rx == NULL)) {
        return -1;
    }
    for (size_t i = 0u; i < len; ++i) {
        uint8_t tx_byte = (tx != NULL) ? tx[i] : 0x00u;
        while (SPI_GetFlagStatus(SPI_FLAG_TXE) == RESET) {}
        SPI_SendData(tx_byte);
        while (SPI_GetFlagStatus(SPI_FLAG_RXNE) == RESET) {}
        uint8_t rx_byte = SPI_ReceiveData();
        if (rx != NULL) {
            rx[i] = rx_byte;
        }
    }
    while (SPI_GetFlagStatus(SPI_FLAG_BSY) != RESET) {}
    return 0;
}

static void sdk_pin_write(void *user, ads1299_platform_pin_t pin, int level)
{
    stm8_ads1299_sdk_context_t *ctx = (stm8_ads1299_sdk_context_t *)user;
    stm8_board_resource_t raw = STM8_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return;
    }
    GPIO_TypeDef *port = (GPIO_TypeDef *)(uintptr_t)((uint32_t)raw >> 8);
    GPIO_Pin_TypeDef mask = (GPIO_Pin_TypeDef)(raw & 0xFF);
    if (level) {
        GPIO_WriteHigh(port, mask);
    } else {
        GPIO_WriteLow(port, mask);
    }
}

static int sdk_pin_read(void *user, ads1299_platform_pin_t pin)
{
    stm8_ads1299_sdk_context_t *ctx = (stm8_ads1299_sdk_context_t *)user;
    stm8_board_resource_t raw = STM8_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return 1;
    }
    GPIO_TypeDef *port = (GPIO_TypeDef *)(uintptr_t)((uint32_t)raw >> 8);
    GPIO_Pin_TypeDef mask = (GPIO_Pin_TypeDef)(raw & 0xFF);
    return (GPIO_ReadInputPin(port, mask) != RESET) ? 1 : 0;
}

static void sdk_delay_us(void *user, uint32_t delay_us)
{
    (void)user;
    /* Calibrate loop iterations against fMASTER in the target board project. */
    volatile uint32_t cycles = delay_us * 4u;
    while (cycles-- != 0u) {}
}

int stm8_ads1299_sdk_make_hal(
    const stm8_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    if (cfg == NULL || out_hal == NULL ||
        !stm8_ads1299_board_config_is_complete(cfg)) {
        return STM8_ADS1299_BIND_ERR_CONFIG;
    }

    g_ctx.cfg = *cfg;
    SPI_DeInit();
    SPI_Init(SPI_FIRSTBIT_MSB,
             SPI_BAUDRATEPRESCALER_16,
             SPI_MODE_MASTER,
             SPI_CLOCKPOLARITY_LOW,
             SPI_CLOCKPHASE_2EDGE,
             SPI_DATADIRECTION_2LINES_FULLDUPLEX,
             SPI_NSS_SOFT,
             0x07u);
    SPI_Cmd(ENABLE);
    g_ctx.initialized = 1u;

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
    return STM8_ADS1299_BIND_OK;
}

#endif /* STM8_ADS1299_ENABLE_STM8_SPL_ADAPTER */
