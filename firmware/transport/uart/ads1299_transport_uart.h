#ifndef ADS1299_TRANSPORT_UART_H
#define ADS1299_TRANSPORT_UART_H

#include <stddef.h>
#include <stdint.h>

#include "ads1299_transport.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Minimum valid 8N1 baud rate for 49-byte packets at 250 SPS (122.5 kbps > 115200). */
#define ADS1299_TRANSPORT_UART_MIN_BAUD 230400u

typedef struct {
    void *user;
    uint32_t baud_rate;
    size_t tx_fifo_chunk;
    ads1299_transport_write_fn write_nonblocking;
    ads1299_transport_flush_fn flush;
} ads1299_transport_uart_config_t;

typedef struct {
    ads1299_transport_uart_config_t cfg;
    uint64_t bytes_sent;
    uint32_t write_failures;
} ads1299_transport_uart_t;

int ads1299_transport_uart_init(ads1299_transport_uart_t *ctx,
                                const ads1299_transport_uart_config_t *cfg,
                                ads1299_transport_t *out_transport);

#ifdef __cplusplus
}
#endif

#endif
