#ifndef RPI_BCM2711_BCM2712_ADS1299_LINUX_PORT_H
#define RPI_BCM2711_BCM2712_ADS1299_LINUX_PORT_H

#include <stdint.h>
#include "ads1299_port.h"

typedef struct {
    const char *spidev_path;
    const char *gpiochip_path;
    uint32_t spi_hz;
    unsigned int cs_line;
    unsigned int reset_line;
    unsigned int pwdn_line;
    unsigned int start_line;
    unsigned int drdy_line;
} rpi_ads1299_linux_config_t;

typedef struct {
    int spi_fd;
    int cs_fd;
    int reset_fd;
    int pwdn_fd;
    int start_fd;
    int drdy_fd;
    uint32_t spi_hz;
} rpi_ads1299_linux_t;

int rpi_ads1299_linux_open(rpi_ads1299_linux_t *ctx,
                              const rpi_ads1299_linux_config_t *config);
void rpi_ads1299_linux_close(rpi_ads1299_linux_t *ctx);
int rpi_ads1299_linux_bind(rpi_ads1299_linux_t *ctx,
                              ads1299_port_t *port);

#endif
