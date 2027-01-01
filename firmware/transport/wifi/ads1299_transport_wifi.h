#ifndef ADS1299_TRANSPORT_WIFI_H
#define ADS1299_TRANSPORT_WIFI_H

#include <stddef.h>
#include <stdint.h>

#include "ads1299_transport.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ADS1299_TRANSPORT_WIFI_DEFAULT_MTU 1400u

typedef int (*ads1299_transport_wifi_connected_fn)(void *user);

typedef struct {
    void *user;
    size_t max_datagram_bytes; /* 0 = stream (TCP); >0 = bounded chunk (UDP/TCP segment). */
    ads1299_transport_wifi_connected_fn is_connected;
    ads1299_transport_write_fn socket_send;
    ads1299_transport_flush_fn flush;
} ads1299_transport_wifi_config_t;

typedef struct {
    ads1299_transport_wifi_config_t cfg;
    uint64_t bytes_sent;
    uint32_t dropped_offline;
} ads1299_transport_wifi_t;

int ads1299_transport_wifi_init(ads1299_transport_wifi_t *ctx,
                                const ads1299_transport_wifi_config_t *cfg,
                                ads1299_transport_t *out_transport);

#ifdef __cplusplus
}
#endif

#endif
