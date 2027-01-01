#ifndef ADS1299_TRANSPORT_BLE_H
#define ADS1299_TRANSPORT_BLE_H

#include <stddef.h>
#include <stdint.h>

#include "ads1299_transport.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ADS1299_TRANSPORT_BLE_MIN_ATT_MTU 23u
#define ADS1299_TRANSPORT_BLE_ATT_OVERHEAD 3u

typedef int (*ads1299_transport_ble_subscribed_fn)(void *user);

typedef struct {
    void *user;
    uint16_t att_mtu; /* Negotiated ATT_MTU (>= 23); payload chunk is att_mtu - 3. */
    ads1299_transport_ble_subscribed_fn is_subscribed;
    ads1299_transport_write_fn notify_chunk;
} ads1299_transport_ble_config_t;

typedef struct {
    ads1299_transport_ble_config_t cfg;
    uint64_t notifications_sent;
    uint32_t dropped_unsubscribed;
} ads1299_transport_ble_t;

int ads1299_transport_ble_init(ads1299_transport_ble_t *ctx,
                               const ads1299_transport_ble_config_t *cfg,
                               ads1299_transport_t *out_transport);

int ads1299_transport_ble_update_mtu(ads1299_transport_ble_t *ctx,
                                     ads1299_transport_t *transport,
                                     uint16_t new_att_mtu);

#ifdef __cplusplus
}
#endif

#endif
