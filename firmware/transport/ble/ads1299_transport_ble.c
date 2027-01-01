#include "ads1299_transport_ble.h"

static size_t ble_write_shim(void *user, const uint8_t *data, size_t length)
{
    ads1299_transport_ble_t *ctx = (ads1299_transport_ble_t *)user;
    size_t sent;

    if (!ctx || !ctx->cfg.notify_chunk || (!data && length != 0u)) {
        return 0u;
    }
    if (ctx->cfg.is_subscribed && !ctx->cfg.is_subscribed(ctx->cfg.user)) {
        ctx->dropped_unsubscribed++;
        return 0u;
    }
    sent = ctx->cfg.notify_chunk(ctx->cfg.user, data, length);
    if (sent == 0u || sent > length) {
        return 0u;
    }
    ctx->notifications_sent++;
    return sent;
}

int ads1299_transport_ble_init(ads1299_transport_ble_t *ctx,
                               const ads1299_transport_ble_config_t *cfg,
                               ads1299_transport_t *out_transport)
{
    if (!ctx || !cfg || !out_transport || !cfg->notify_chunk) {
        return -1;
    }
    if (cfg->att_mtu < ADS1299_TRANSPORT_BLE_MIN_ATT_MTU) {
        return -1;
    }
    ctx->cfg = *cfg;
    ctx->notifications_sent = 0u;
    ctx->dropped_unsubscribed = 0u;

    out_transport->user = ctx;
    out_transport->kind = ADS1299_TRANSPORT_BLE;
    out_transport->write = ble_write_shim;
    out_transport->flush = NULL;
    out_transport->max_chunk = (size_t)(cfg->att_mtu - ADS1299_TRANSPORT_BLE_ATT_OVERHEAD);
    return 0;
}

int ads1299_transport_ble_update_mtu(ads1299_transport_ble_t *ctx,
                                     ads1299_transport_t *transport,
                                     uint16_t new_att_mtu)
{
    if (!ctx || !transport || new_att_mtu < ADS1299_TRANSPORT_BLE_MIN_ATT_MTU) {
        return -1;
    }
    ctx->cfg.att_mtu = new_att_mtu;
    transport->max_chunk = (size_t)(new_att_mtu - ADS1299_TRANSPORT_BLE_ATT_OVERHEAD);
    return 0;
}
