#include "ads1299_transport_ethernet.h"

static size_t eth_write_shim(void *user, const uint8_t *data, size_t length)
{
    ads1299_transport_ethernet_t *ctx = (ads1299_transport_ethernet_t *)user;
    size_t sent;

    if (!ctx || !ctx->cfg.socket_send || (!data && length != 0u)) {
        return 0u;
    }
    if (ctx->cfg.is_link_up && !ctx->cfg.is_link_up(ctx->cfg.user)) {
        ctx->dropped_link_down++;
        return 0u;
    }
    sent = ctx->cfg.socket_send(ctx->cfg.user, data, length);
    if (sent == 0u || sent > length) {
        return 0u;
    }
    ctx->bytes_sent += (uint64_t)sent;
    return sent;
}

static int eth_flush_shim(void *user)
{
    ads1299_transport_ethernet_t *ctx = (ads1299_transport_ethernet_t *)user;
    if (!ctx) {
        return -1;
    }
    if (!ctx->cfg.flush) {
        return 0;
    }
    return ctx->cfg.flush(ctx->cfg.user);
}

int ads1299_transport_ethernet_init(ads1299_transport_ethernet_t *ctx,
                                    const ads1299_transport_ethernet_config_t *cfg,
                                    ads1299_transport_t *out_transport)
{
    if (!ctx || !cfg || !out_transport || !cfg->socket_send) {
        return -1;
    }
    ctx->cfg = *cfg;
    ctx->bytes_sent = 0u;
    ctx->dropped_link_down = 0u;

    out_transport->user = ctx;
    out_transport->kind = ADS1299_TRANSPORT_ETHERNET;
    out_transport->write = eth_write_shim;
    out_transport->flush = cfg->flush ? eth_flush_shim : NULL;
    out_transport->max_chunk = cfg->max_payload_bytes;
    return 0;
}
