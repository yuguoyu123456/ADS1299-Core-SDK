#include "ads1299_transport_usb.h"

static size_t usb_write_shim(void *user, const uint8_t *data, size_t length)
{
    ads1299_transport_usb_t *ctx = (ads1299_transport_usb_t *)user;
    size_t written;

    if (!ctx || !ctx->cfg.write_endpoint || (!data && length != 0u)) {
        return 0u;
    }
    if (ctx->cfg.is_configured && !ctx->cfg.is_configured(ctx->cfg.user)) {
        ctx->dropped_disconnected++;
        return 0u;
    }
    written = ctx->cfg.write_endpoint(ctx->cfg.user, data, length);
    if (written == 0u || written > length) {
        return 0u;
    }
    ctx->bytes_sent += (uint64_t)written;
    return written;
}

static int usb_flush_shim(void *user)
{
    ads1299_transport_usb_t *ctx = (ads1299_transport_usb_t *)user;
    if (!ctx) {
        return -1;
    }
    if (!ctx->cfg.flush) {
        return 0;
    }
    return ctx->cfg.flush(ctx->cfg.user);
}

int ads1299_transport_usb_init(ads1299_transport_usb_t *ctx,
                               const ads1299_transport_usb_config_t *cfg,
                               ads1299_transport_t *out_transport)
{
    if (!ctx || !cfg || !out_transport || !cfg->write_endpoint) {
        return -1;
    }
    if (cfg->max_packet_size == 0u) {
        return -1;
    }
    ctx->cfg = *cfg;
    ctx->bytes_sent = 0u;
    ctx->dropped_disconnected = 0u;

    out_transport->user = ctx;
    out_transport->kind = ADS1299_TRANSPORT_USB;
    out_transport->write = usb_write_shim;
    out_transport->flush = cfg->flush ? usb_flush_shim : NULL;
    out_transport->max_chunk = cfg->max_packet_size;
    return 0;
}
