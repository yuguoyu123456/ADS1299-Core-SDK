#ifndef JETSON_ORIN_ADS1299_BOARD_CONFIG_H
#define JETSON_ORIN_ADS1299_BOARD_CONFIG_H

#include <limits.h>
#include <stdint.h>

/* Orin_Nano_NX Linux board configuration. Edit this file only for bring-up.
 * Resolve device nodes and GPIO line offsets from the exact carrier/BSP.
 * UINT_MAX means "not configured" so the example fails safely. */
#define JETSON_ORIN_ADS1299_SPIDEV          "/dev/spidev0.0"
#define JETSON_ORIN_ADS1299_GPIOCHIP        "/dev/gpiochip0"
#define JETSON_ORIN_ADS1299_SPI_HZ          1000000u

#define JETSON_ORIN_ADS1299_CS_LINE         UINT_MAX
#define JETSON_ORIN_ADS1299_RESET_LINE      UINT_MAX
#define JETSON_ORIN_ADS1299_PWDN_LINE       UINT_MAX
#define JETSON_ORIN_ADS1299_START_LINE      UINT_MAX
#define JETSON_ORIN_ADS1299_DRDY_LINE       UINT_MAX

#endif
