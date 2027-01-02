#ifndef ADS1299_PACKET_H
#define ADS1299_PACKET_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ADS1299_PACKET_SYNC0        0xA5u
#define ADS1299_PACKET_SYNC1        0x5Au
#define ADS1299_PACKET_VERSION      0x00u
#define ADS1299_PACKET_CHANNELS     8u
#define ADS1299_PACKET_STATUS_BYTES 3u
#define ADS1299_PACKET_SIZE         49u

/* Canonical packet byte offsets. Keep these shared across MCU/FPGA/host ports. */
#define ADS1299_PACKET_OFFSET_SYNC0      0u
#define ADS1299_PACKET_OFFSET_SYNC1      1u
#define ADS1299_PACKET_OFFSET_VERSION    2u
#define ADS1299_PACKET_OFFSET_FLAGS      3u
#define ADS1299_PACKET_OFFSET_SEQUENCE   4u
#define ADS1299_PACKET_OFFSET_TIMESTAMP  8u
#define ADS1299_PACKET_OFFSET_STATUS     12u
#define ADS1299_PACKET_OFFSET_CHANNELS   15u
#define ADS1299_PACKET_OFFSET_CRC        47u

/*
 * Backwards-compatible FLAGS bit layout (version 0x00):
 *   bits[2:0] : zero-based device_index (0..7) in a multi-ADS1299 8..64CH group
 *   bits[5:3] : (device_count - 1) (0 -> 1 chip / 8CH default; 7 -> 8 chips / 64CH)
 *   bit[6]    : ring-buffer / FIFO overflow occurred prior to this sample
 *   bit[7]    : lead-off or PGA rail alert observed on this frame
 * Single-chip legacy senders passing flags=0x00 decode naturally as
 * device_index=0, device_count=1, overflow=0, alert=0.
 */
#define ADS1299_PACKET_FLAG_DEV_INDEX_MASK  0x07u
#define ADS1299_PACKET_FLAG_DEV_COUNT_MASK  0x38u
#define ADS1299_PACKET_FLAG_DEV_COUNT_SHIFT 3u
#define ADS1299_PACKET_FLAG_OVERFLOW        0x40u
#define ADS1299_PACKET_FLAG_ALERT           0x80u

static inline uint8_t ads1299_packet_make_flags(uint8_t device_index_0_to_7,
                                                uint8_t device_count_1_to_8,
                                                int overflow,
                                                int alert) {
    const uint8_t count_m1 = (device_count_1_to_8 >= 1u && device_count_1_to_8 <= 8u)
                                 ? (uint8_t)(device_count_1_to_8 - 1u)
                                 : 0u;
    uint8_t flags = (uint8_t)((device_index_0_to_7 & ADS1299_PACKET_FLAG_DEV_INDEX_MASK) |
                              ((uint8_t)(count_m1 << ADS1299_PACKET_FLAG_DEV_COUNT_SHIFT) &
                               ADS1299_PACKET_FLAG_DEV_COUNT_MASK));
    if (overflow) flags = (uint8_t)(flags | ADS1299_PACKET_FLAG_OVERFLOW);
    if (alert)    flags = (uint8_t)(flags | ADS1299_PACKET_FLAG_ALERT);
    return flags;
}

static inline uint8_t ads1299_packet_flag_device_index(uint8_t flags) {
    return (uint8_t)(flags & ADS1299_PACKET_FLAG_DEV_INDEX_MASK);
}

static inline uint8_t ads1299_packet_flag_device_count(uint8_t flags) {
    return (uint8_t)(((flags & ADS1299_PACKET_FLAG_DEV_COUNT_MASK) >>
                      ADS1299_PACKET_FLAG_DEV_COUNT_SHIFT) + 1u);
}

typedef struct {
    uint8_t version;
    uint8_t flags;
    uint32_t sequence;
    uint32_t timestamp_us;
    uint8_t status[ADS1299_PACKET_STATUS_BYTES];
    int32_t channels[ADS1299_PACKET_CHANNELS];
} ads1299_packet_decoded_t;

/**
 * Zero-heap stateful byte-stream resynchronizer for UART/USB/BLE/TCP chunks.
 * Recover valid 49-byte packets across arbitrary fragmentation, garbage bytes,
 * and corrupted mid-stream CRCs while tracking resync and CRC error counters.
 */
typedef struct {
    uint8_t buf[ADS1299_PACKET_SIZE];
    uint8_t count;
    uint32_t valid_packets;
    uint32_t crc_errors;
    uint32_t resync_bytes;
} ads1299_packet_stream_t;

uint16_t ads1299_crc16_ccitt(const uint8_t *data, size_t len);

size_t ads1299_packet_encode(uint8_t *out,
                             size_t capacity,
                             uint8_t flags,
                             uint32_t sequence,
                             uint32_t timestamp_us,
                             const uint8_t status[ADS1299_PACKET_STATUS_BYTES],
                             const int32_t channels[ADS1299_PACKET_CHANNELS]);

/*
 * Validate framing, supported protocol version, and CRC of one canonical
 * 49-byte packet. Returns 1 for valid, 0 for invalid.
 */
int ads1299_packet_validate(const uint8_t *packet, size_t len);

/*
 * Validate and decode one canonical packet into host-native integer fields.
 * Returns 1 on success, 0 on invalid input/CRC/version.
 */
int ads1299_packet_decode(const uint8_t *packet,
                          size_t len,
                          ads1299_packet_decoded_t *decoded);

/** Reset a stateful packet stream parser. */
void ads1299_packet_stream_init(ads1299_packet_stream_t *stream);

/**
 * Feed one byte into the stream resynchronizer.
 * Returns 1 and populates `out_decoded` when a complete valid 49-byte packet
 * finishes on this byte; returns 0 otherwise.
 */
int ads1299_packet_stream_push_byte(ads1299_packet_stream_t *stream,
                                    uint8_t byte,
                                    ads1299_packet_decoded_t *out_decoded);

#ifdef __cplusplus
}
#endif
#endif
