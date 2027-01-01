#include <assert.h>
#include <stdint.h>
#include <string.h>

#include "ads1299_packet.h"
#include "ads1299_transport.h"
#include "ads1299_transport_uart.h"
#include "ads1299_transport_usb.h"
#include "ads1299_transport_ble.h"
#include "ads1299_transport_wifi.h"
#include "ads1299_transport_ethernet.h"

typedef struct {
    uint8_t buf[256];
    size_t len;
    size_t calls;
    size_t max_seen_chunk;
    int ready;
    int flushed;
} mock_link_t;

static size_t mock_write(void *user, const uint8_t *data, size_t len)
{
    mock_link_t *m = (mock_link_t *)user;
    if (!m || m->len + len > sizeof(m->buf)) return 0u;
    memcpy(&m->buf[m->len], data, len);
    m->len += len;
    m->calls++;
    if (len > m->max_seen_chunk) m->max_seen_chunk = len;
    return len;
}

static int mock_flush(void *user)
{
    mock_link_t *m = (mock_link_t *)user;
    if (!m) return -1;
    m->flushed++;
    return 0;
}

static int mock_ready(void *user)
{
    mock_link_t *m = (mock_link_t *)user;
    return m ? m->ready : 0;
}

static void assert_valid_sample_packet(const uint8_t *buf, size_t len, uint32_t seq)
{
    ads1299_packet_decoded_t decoded;
    assert(len == ADS1299_PACKET_SIZE);
    assert(ads1299_packet_decode(buf, len, &decoded) == 1);
    assert(decoded.sequence == seq);
    assert(decoded.channels[0] == 100);
    assert(decoded.channels[7] == -800);
}

int main(void)
{
    const uint8_t status[ADS1299_PACKET_STATUS_BYTES] = {0xC0u, 0x00u, 0x00u};
    const int32_t ch[ADS1299_PACKET_CHANNELS] = {100, 200, 300, 400, -500, -600, -700, -800};

    /* 1. UART backend: rejects low baud, sends full 49-byte packet cleanly. */
    {
        mock_link_t link = {0};
        ads1299_transport_uart_t ctx;
        ads1299_transport_t tr;
        ads1299_transport_uart_config_t cfg = {
            .user = &link,
            .baud_rate = 9600u,
            .tx_fifo_chunk = 16u,
            .write_nonblocking = mock_write,
            .flush = mock_flush,
        };
        assert(ads1299_transport_uart_init(&ctx, &cfg, &tr) == -1);
        cfg.baud_rate = 921600u;
        assert(ads1299_transport_uart_init(&ctx, &cfg, &tr) == 0);
        assert(tr.kind == ADS1299_TRANSPORT_UART);
        assert(ads1299_transport_send_sample(&tr, 0x01u, 11u, 1000u, status, ch) == ADS1299_TRANSPORT_OK);
        assert(link.max_seen_chunk <= 16u);
        assert(link.flushed == 1);
        assert(ctx.bytes_sent == ADS1299_PACKET_SIZE);
        assert_valid_sample_packet(link.buf, link.len, 11u);
    }

    /* 2. USB backend: drops when unconfigured, sends 64-byte FS chunks when ready. */
    {
        mock_link_t link = {.ready = 0};
        ads1299_transport_usb_t ctx;
        ads1299_transport_t tr;
        ads1299_transport_usb_config_t cfg = {
            .user = &link,
            .max_packet_size = ADS1299_TRANSPORT_USB_FS_MPS,
            .is_configured = mock_ready,
            .write_endpoint = mock_write,
            .flush = mock_flush,
        };
        assert(ads1299_transport_usb_init(&ctx, &cfg, &tr) == 0);
        assert(ads1299_transport_send_sample(&tr, 0u, 22u, 2000u, status, ch) == ADS1299_TRANSPORT_WRITE_FAILED);
        assert(ctx.dropped_disconnected == 1u);
        link.ready = 1;
        assert(ads1299_transport_send_sample(&tr, 0u, 22u, 2000u, status, ch) == ADS1299_TRANSPORT_OK);
        assert(ctx.bytes_sent == ADS1299_PACKET_SIZE);
        assert_valid_sample_packet(link.buf, link.len, 22u);
    }

    /* 3. BLE backend: enforces ATT_MTU >= 23, fragments at ATT_MTU - 3, supports MTU update. */
    {
        mock_link_t link = {.ready = 0};
        ads1299_transport_ble_t ctx;
        ads1299_transport_t tr;
        ads1299_transport_ble_config_t cfg = {
            .user = &link,
            .att_mtu = 20u,
            .is_subscribed = mock_ready,
            .notify_chunk = mock_write,
        };
        assert(ads1299_transport_ble_init(&ctx, &cfg, &tr) == -1);
        cfg.att_mtu = 23u;
        assert(ads1299_transport_ble_init(&ctx, &cfg, &tr) == 0);
        assert(tr.max_chunk == 20u);
        assert(ads1299_transport_send_sample(&tr, 0u, 33u, 3000u, status, ch) == ADS1299_TRANSPORT_WRITE_FAILED);
        assert(ctx.dropped_unsubscribed == 1u);

        link.ready = 1;
        assert(ads1299_transport_send_sample(&tr, 0u, 33u, 3000u, status, ch) == ADS1299_TRANSPORT_OK);
        assert(link.max_seen_chunk == 20u);
        assert(link.calls == 3u); /* 20 + 20 + 9 = 49 bytes */
        assert_valid_sample_packet(link.buf, link.len, 33u);

        assert(ads1299_transport_ble_update_mtu(&ctx, &tr, 247u) == 0);
        assert(tr.max_chunk == 244u);
    }

    /* 4. Wi-Fi backend: offline guard + full packet delivery. */
    {
        mock_link_t link = {.ready = 0};
        ads1299_transport_wifi_t ctx;
        ads1299_transport_t tr;
        ads1299_transport_wifi_config_t cfg = {
            .user = &link,
            .max_datagram_bytes = ADS1299_TRANSPORT_WIFI_DEFAULT_MTU,
            .is_connected = mock_ready,
            .socket_send = mock_write,
            .flush = mock_flush,
        };
        assert(ads1299_transport_wifi_init(&ctx, &cfg, &tr) == 0);
        assert(ads1299_transport_send_sample(&tr, 0u, 44u, 4000u, status, ch) == ADS1299_TRANSPORT_WRITE_FAILED);
        assert(ctx.dropped_offline == 1u);
        link.ready = 1;
        assert(ads1299_transport_send_sample(&tr, 0u, 44u, 4000u, status, ch) == ADS1299_TRANSPORT_OK);
        assert_valid_sample_packet(link.buf, link.len, 44u);
    }

    /* 5. Ethernet backend: link-down guard + full packet delivery. */
    {
        mock_link_t link = {.ready = 0};
        ads1299_transport_ethernet_t ctx;
        ads1299_transport_t tr;
        ads1299_transport_ethernet_config_t cfg = {
            .user = &link,
            .max_payload_bytes = ADS1299_TRANSPORT_ETHERNET_DEFAULT_MTU,
            .is_link_up = mock_ready,
            .socket_send = mock_write,
            .flush = mock_flush,
        };
        assert(ads1299_transport_ethernet_init(&ctx, &cfg, &tr) == 0);
        assert(ads1299_transport_send_sample(&tr, 0u, 55u, 5000u, status, ch) == ADS1299_TRANSPORT_WRITE_FAILED);
        assert(ctx.dropped_link_down == 1u);
        link.ready = 1;
        assert(ads1299_transport_send_sample(&tr, 0u, 55u, 5000u, status, ch) == ADS1299_TRANSPORT_OK);
        assert_valid_sample_packet(link.buf, link.len, 55u);
    }

    return 0;
}
