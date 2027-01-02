#include "ads1299_packet.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(cond) do { \
    if (!(cond)) { \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        exit(1); \
    } \
} while (0)

static const uint8_t GOLDEN_PACKET[ADS1299_PACKET_SIZE] = {
    0xA5, 0x5A, 0x00, 0x03, 0x40, 0xE2, 0x01, 0x00, 0x06, 0x12, 0x0F, 0x00,
    0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x7F, 0x00, 0x00, 0x00, 0x80, 0xFF, 0x7B,
    0x00, 0x00, 0x00, 0x38, 0xFE, 0xFF, 0xFF, 0x2A, 0x00, 0x00, 0x00, 0x77,
    0x90,
};

static void test_multi_device_flags_and_decode(void) {
    const uint8_t f = ads1299_packet_make_flags(5u, 8u, 1, 0);
    CHECK(ads1299_packet_flag_device_index(f) == 5u);
    CHECK(ads1299_packet_flag_device_count(f) == 8u);
    CHECK((f & ADS1299_PACKET_FLAG_OVERFLOW) != 0u);
    CHECK((f & ADS1299_PACKET_FLAG_ALERT) == 0u);
    CHECK(ads1299_packet_flag_device_index(0u) == 0u);
    CHECK(ads1299_packet_flag_device_count(0u) == 1u);

    ads1299_packet_decoded_t dec;
    CHECK(ads1299_packet_validate(GOLDEN_PACKET, sizeof(GOLDEN_PACKET)) == 1);
    CHECK(ads1299_packet_decode(GOLDEN_PACKET, sizeof(GOLDEN_PACKET), &dec) == 1);
    CHECK(dec.version == 0u && dec.flags == 3u);
    CHECK(dec.sequence == 123456u && dec.timestamp_us == 987654u);
    CHECK(dec.status[0] == 0xC0u);
    CHECK(dec.channels[2] == -1 && dec.channels[3] == 8388607 && dec.channels[4] == -8388608);

    uint8_t bad_ver[ADS1299_PACKET_SIZE];
    memcpy(bad_ver, GOLDEN_PACKET, sizeof(bad_ver));
    bad_ver[2] = 0x01u;
    CHECK(ads1299_packet_validate(bad_ver, sizeof(bad_ver)) == 0);
}

static void test_stream_resynchronizer(void) {
    const uint8_t status[3] = {0xC0u, 0x01u, 0x20u};
    const int32_t ch1[8] = {10, 20, 30, 40, -10, -20, -30, -40};
    const int32_t ch2[8] = {11, 22, 33, 44, -55, -66, -77, -88};
    uint8_t p1[ADS1299_PACKET_SIZE];
    uint8_t p2[ADS1299_PACKET_SIZE];
    uint8_t p_bad[ADS1299_PACKET_SIZE];

    CHECK(ads1299_packet_encode(p1, sizeof(p1), 0u, 1u, 4000u, status, ch1) == ADS1299_PACKET_SIZE);
    CHECK(ads1299_packet_encode(p2, sizeof(p2), 0u, 2u, 8000u, status, ch2) == ADS1299_PACKET_SIZE);
    memcpy(p_bad, p1, sizeof(p_bad));
    p_bad[48] ^= 0xFFu; /* corrupt CRC */

    /* Stream: [noise including false 0xA5 0x5A 0x00] + p1 + p_bad + p2 */
    uint8_t wire[200];
    size_t n = 0u;
    wire[n++] = 0x99u;
    wire[n++] = 0xA5u;
    wire[n++] = 0xA5u;
    wire[n++] = 0x5Au;
    wire[n++] = 0x00u; /* false sync header whose payload+CRC will fail and resync into p1! */
    memcpy(&wire[n], p1, sizeof(p1)); n += sizeof(p1);
    memcpy(&wire[n], p_bad, sizeof(p_bad)); n += sizeof(p_bad);
    memcpy(&wire[n], p2, sizeof(p2)); n += sizeof(p2);

    ads1299_packet_stream_t stream;
    ads1299_packet_stream_init(&stream);
    ads1299_packet_decoded_t out;
    uint32_t seen_seqs[4] = {0};
    size_t seen = 0u;
    for (size_t i = 0u; i < n; ++i) {
        if (ads1299_packet_stream_push_byte(&stream, wire[i], &out)) {
            CHECK(seen < 4u);
            seen_seqs[seen++] = out.sequence;
        }
    }
    CHECK(seen == 2u);
    CHECK(seen_seqs[0] == 1u && seen_seqs[1] == 2u);
    CHECK(stream.crc_errors == 2u);
    CHECK(stream.valid_packets == 2u);
}

int main(void) {
    static const uint8_t crc_check[] = "123456789";
    const uint8_t status[ADS1299_PACKET_STATUS_BYTES] = {0xC0, 0x00, 0x00};
    const int32_t channels[ADS1299_PACKET_CHANNELS] = {
        0, 1, -1, 8388607, -8388608, 123, -456, 42,
    };
    uint8_t packet[ADS1299_PACKET_SIZE];

    CHECK(ads1299_crc16_ccitt(crc_check, sizeof(crc_check) - 1u) == 0x29B1u);
    CHECK(ads1299_packet_encode(packet, sizeof(packet), 3u, 123456u, 987654u, status, channels) == ADS1299_PACKET_SIZE);
    CHECK(memcmp(packet, GOLDEN_PACKET, sizeof(GOLDEN_PACKET)) == 0);
    CHECK(ads1299_packet_encode(packet, ADS1299_PACKET_SIZE - 1u, 3u, 123456u, 987654u, status, channels) == 0u);
    CHECK(ads1299_packet_encode(NULL, sizeof(packet), 3u, 123456u, 987654u, status, channels) == 0u);
    CHECK(ads1299_packet_encode(packet, sizeof(packet), 3u, 123456u, 987654u, NULL, channels) == 0u);
    CHECK(ads1299_packet_encode(packet, sizeof(packet), 3u, 123456u, 987654u, status, NULL) == 0u);

    test_multi_device_flags_and_decode();
    test_stream_resynchronizer();

    puts("ADS1299 host packet golden-vector, multi-device flags & stream resync tests passed");
    return 0;
}
