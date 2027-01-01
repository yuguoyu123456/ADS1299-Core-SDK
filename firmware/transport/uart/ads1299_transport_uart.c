#include "ads1299_transport_uart.h"

static size_t uart_write_shim(void *user, const uint8_t *data, size_t length)
{
    ads1299_transport_uart_t *ctx = (ads1299_transport_uart_t *)user;
    size_t written;

    if (!ctx || !ctx->cfg.write_nonblocking || (!data && length != 0u)) {
        return 0u;
    }
    written = ctx->cfg.write_nonblocking(ctx->cfg.user, data, length);
    if (written == 0u || written > length) {
        ctx->write_failures++;
        return 0u;
    }
    ctx->bytes_sent += (uint64_t)written;
    return written;
}

static int uart_flush_shim(void *user)
{
    ads1299_transport_uart_t *ctx = (ads1299_transport_uart_t *)user;
    if (!ctx) {
        return -1;
    }
    if (!ctx->cfg.flush) {
        return 0;
    }
    return ctx->cfg.flush(ctx->cfg.user);
}

int ads1299_transport_uart_init(ads1299_transport_uart_t *ctx,
                                const ads1299_transport_uart_config_t *cfg,
                                ads1299_transport_t *out_transport)
{
    if (!ctx || !cfg || !out_transport || !cfg->write_nonblocking) {
        return -1;
    }
    if (cfg->baud_rate < ADS1299_TRANSPORT_UART_MIN_BAUD) {
        return -1;
    }
    ctx->cfg = *cfg;
    ctx->bytes_sent = 0u;
    ctx->write_failures = 0u;

    out_transport->user = ctx;
    out_transport->kind = ADS1299_TRANSPORT_UART;
    out_transport->write = uart_write_shim;
    out_transport->flush = cfg->flush ? uart_flush_shim : NULL;
    out_transport->max_chunk = cfg->tx_fifo_chunk;
    return 0;
}
