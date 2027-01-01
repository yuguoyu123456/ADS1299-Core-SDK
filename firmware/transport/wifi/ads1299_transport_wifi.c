#include "ads1299_transport_wifi.h"

static size_t wifi_write_shim(void *user, const uint8_t *data, size_t length)
{
    ads1299_transport_wifi_t *ctx = (ads1299_transport_wifi_t *)user;
    size_t sent;

    if (!ctx || !ctx->cfg.socket_send || (!data && length != 0u)) {
        return 0u;
    }
    if (ctx->cfg.is_connected && !ctx->cfg.is_connected(ctx->cfg.user)) {
        ctx->dropped_offline++;
        return 0u;
    }
    sent = ctx->cfg.socket_send(ctx->cfg.user, data, length);
    if (sent == 0u || sent > length) {
        return 0u;
    }
    ctx->bytes_sent += (uint64_t)sent;
    return sent;
}

static int wifi_flush_shim(void *user)
{
    ads1299_transport_wifi_t *ctx = (ads1299_transport_wifi_t *)user;
    if (!ctx) {
        return -1;
    }
    if (!ctx->cfg.flush) {
        return 0;
    }
    return ctx->cfg.flush(ctx->cfg.user);
}

int ads1299_transport_wifi_init(ads1299_transport_wifi_t *ctx,
                                const ads1299_transport_wifi_config_t *cfg,
                                ads1299_transport_t *out_transport)
{
    if (!ctx || !cfg || !out_transport || !cfg->socket_send) {
        return -1;
    }
    ctx->cfg = *cfg;
    ctx->bytes_sent = 0u;
    ctx->dropped_offline = 0u;

    out_transport->user = ctx;
    out_transport->kind = ADS1299_TRANSPORT_WIFI;
    out_transport->write = wifi_write_shim;
    out_transport->flush = cfg->flush ? wifi_flush_shim : NULL;
    out_transport->max_chunk = cfg->max_datagram_bytes;
    return 0;
}
