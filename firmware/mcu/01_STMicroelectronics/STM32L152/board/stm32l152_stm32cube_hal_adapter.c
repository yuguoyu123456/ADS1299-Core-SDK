/*
 * Optional STM32Cube HAL adapter for STM32L152.
 *
 * This translation unit is intentionally opt-in. Define STM32L152_ADS1299_ENABLE_STM32CUBE_HAL_ADAPTER=1 inside
 * a real STM32Cube HAL project after assigning board resources in
 * board/board_ads1299_config.h. Generic host builds leave it disabled so
 * host tests stay independent of vendor headers.
 *
 * Transport invariants: SPI Master/Controller, Mode 1 (CPOL=0, CPHA=1),
 * 8-bit transfers, MSB-first, software-owned CS. ADS1299 register and frame
 * protocol logic remains exclusively in firmware/core_driver/ads1299.
 */

#include "board_ads1299_binding.h"

#if defined(STM32L152_ADS1299_ENABLE_STM32CUBE_HAL_ADAPTER)

#include <stddef.h>
#include <stdint.h>

#include "stm32l1xx_hal.h"

/* Supply board-resolved SPI_HandleTypeDef and GPIO_TypeDef/pin table in project. */
extern SPI_HandleTypeDef *ads1299_board_get_spi(int32_t instance);
extern void ads1299_board_gpio_write(int32_t pin_id, int level);
extern int ads1299_board_gpio_read(int32_t pin_id);

typedef struct {
    SPI_HandleTypeDef *hspi;
    stm32l152_ads1299_board_config_t cfg;
} stm32l152_ads1299_sdk_context_t;

static stm32l152_ads1299_sdk_context_t g_ctx;

static int resolve_board_pin(const stm32l152_ads1299_board_config_t *cfg,
                             ads1299_platform_pin_t pin,
                             stm32l152_board_resource_t *out_raw)
{
    stm32l152_board_resource_t raw = STM32L152_BOARD_RESOURCE_UNASSIGNED;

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
    if (raw == STM32L152_BOARD_RESOURCE_UNASSIGNED) {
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
    stm32l152_ads1299_sdk_context_t *ctx = (stm32l152_ads1299_sdk_context_t *)user;
    if (ctx == NULL || len == 0u || (tx == NULL && rx == NULL)) {
        return -1;
    }
    if (ctx->hspi == NULL) {
        return -1;
    }
    HAL_StatusTypeDef st;
    if (tx != NULL && rx != NULL) {
        st = HAL_SPI_TransmitReceive(ctx->hspi, (uint8_t *)tx, rx, (uint16_t)len, 100u);
    } else if (tx != NULL) {
        st = HAL_SPI_Transmit(ctx->hspi, (uint8_t *)tx, (uint16_t)len, 100u);
    } else if (rx != NULL) {
        st = HAL_SPI_Receive(ctx->hspi, rx, (uint16_t)len, 100u);
    } else {
        return -1;
    }
    return (st == HAL_OK) ? 0 : -1;
}

static void sdk_pin_write(void *user, ads1299_platform_pin_t pin, int level)
{
    stm32l152_ads1299_sdk_context_t *ctx = (stm32l152_ads1299_sdk_context_t *)user;
    stm32l152_board_resource_t raw = STM32L152_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return;
    }
    ads1299_board_gpio_write(raw, level ? 1 : 0);
}

static int sdk_pin_read(void *user, ads1299_platform_pin_t pin)
{
    stm32l152_ads1299_sdk_context_t *ctx = (stm32l152_ads1299_sdk_context_t *)user;
    stm32l152_board_resource_t raw = STM32L152_BOARD_RESOURCE_UNASSIGNED;

    if (ctx == NULL || resolve_board_pin(&ctx->cfg, pin, &raw) != 0) {
        return 1;
    }
    return ads1299_board_gpio_read(raw) ? 1 : 0;
}

static void sdk_delay_us(void *user, uint32_t delay_us)
{
    (void)user;
    uint32_t ms = (delay_us + 999u) / 1000u;
    if (ms > 0u) {
        HAL_Delay(ms);
    }
}

int stm32l152_ads1299_sdk_make_hal(
    const stm32l152_ads1299_board_config_t *cfg,
    ads1299_platform_hal_t *out_hal)
{
    if (cfg == NULL || out_hal == NULL ||
        !stm32l152_ads1299_board_config_is_complete(cfg)) {
        return STM32L152_ADS1299_BIND_ERR_CONFIG;
    }

    g_ctx.cfg = *cfg;
    g_ctx.hspi = ads1299_board_get_spi(cfg->spi_instance);
    if (g_ctx.hspi == NULL) {
        return -3;
    }
    /* Verify SPI Mode 1 (CPOL=0, CPHA=1) and MSB-first in CubeMX SPI init. */
    if (g_ctx.hspi->Init.CLKPolarity != SPI_POLARITY_LOW ||
        g_ctx.hspi->Init.CLKPhase != SPI_PHASE_2EDGE ||
        g_ctx.hspi->Init.FirstBit != SPI_FIRSTBIT_MSB) {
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
    return STM32L152_ADS1299_BIND_OK;
}

#endif /* STM32L152_ADS1299_ENABLE_STM32CUBE_HAL_ADAPTER */
