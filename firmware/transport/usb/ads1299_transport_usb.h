#ifndef ADS1299_TRANSPORT_USB_H
#define ADS1299_TRANSPORT_USB_H

#include <stddef.h>
#include <stdint.h>

#include "ads1299_transport.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ADS1299_TRANSPORT_USB_FS_MPS 64u
#define ADS1299_TRANSPORT_USB_HS_MPS 512u

typedef int (*ads1299_transport_usb_ready_fn)(void *user);

typedef struct {
    void *user;
    size_t max_packet_size; /* Typically 64 (Full-Speed) or 512 (High-Speed). */
    ads1299_transport_usb_ready_fn is_configured;
    ads1299_transport_write_fn write_endpoint;
    ads1299_transport_flush_fn flush;
} ads1299_transport_usb_config_t;

typedef struct {
    ads1299_transport_usb_config_t cfg;
    uint64_t bytes_sent;
    uint32_t dropped_disconnected;
} ads1299_transport_usb_t;

int ads1299_transport_usb_init(ads1299_transport_usb_t *ctx,
                               const ads1299_transport_usb_config_t *cfg,
                               ads1299_transport_t *out_transport);

#ifdef __cplusplus
}
#endif

#endif
