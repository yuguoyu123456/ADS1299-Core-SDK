#ifndef ADS1299_TRANSPORT_ETHERNET_H
#define ADS1299_TRANSPORT_ETHERNET_H

#include <stddef.h>
#include <stdint.h>

#include "ads1299_transport.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ADS1299_TRANSPORT_ETHERNET_DEFAULT_MTU 1460u

typedef int (*ads1299_transport_eth_link_up_fn)(void *user);

typedef struct {
    void *user;
    size_t max_payload_bytes; /* 0 = stream; >0 = bounded socket write size. */
    ads1299_transport_eth_link_up_fn is_link_up;
    ads1299_transport_write_fn socket_send;
    ads1299_transport_flush_fn flush;
} ads1299_transport_ethernet_config_t;

typedef struct {
    ads1299_transport_ethernet_config_t cfg;
    uint64_t bytes_sent;
    uint32_t dropped_link_down;
} ads1299_transport_ethernet_t;

int ads1299_transport_ethernet_init(ads1299_transport_ethernet_t *ctx,
                                    const ads1299_transport_ethernet_config_t *cfg,
                                    ads1299_transport_t *out_transport);

#ifdef __cplusplus
}
#endif

#endif
