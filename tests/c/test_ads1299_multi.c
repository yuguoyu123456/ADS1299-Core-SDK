#include "ads1299.h"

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

typedef struct {
    uint8_t id_byte;
    int32_t base_code;
} sim_chip_t;

static int sim_spi(void *user, const uint8_t *tx, uint8_t *rx, size_t len) {
    sim_chip_t *chip = (sim_chip_t *)user;
    if (rx) {
        memset(rx, 0, len);
        if (len == 1u && !tx) {
            rx[0] = chip->id_byte;
        } else if (len == 1u && tx && tx[0] == 0x00u) {
            rx[0] = chip->id_byte;
        } else if (len == 27u) {
            rx[0] = 0xC0u;
            for (uint8_t c = 0u; c < 8u; ++c) {
                const uint32_t v = (uint32_t)(chip->base_code + (int32_t)c) & 0x00FFFFFFu;
                rx[3u + c * 3u + 0u] = (uint8_t)((v >> 16) & 0xFFu);
                rx[3u + c * 3u + 1u] = (uint8_t)((v >> 8) & 0xFFu);
                rx[3u + c * 3u + 2u] = (uint8_t)(v & 0xFFu);
            }
        }
    }
    return 0;
}

static void noop_cs(void *user, int level) { (void)user; (void)level; }
static void noop_delay(void *user, uint32_t us) { (void)user; (void)us; }

static void test_mixed_variant_daisy_decode(void) {
    const ads1299_variant_t variants[2] = {
        ADS1299_VARIANT_4CH, ADS1299_VARIANT_6CH
    };
    uint8_t raw[36] = {0};
    raw[0] = 0xC0u;
    raw[5] = 0x01u;
    raw[15] = 0xC0u;
    raw[20] = 0x02u;

    ads1299_chain_frame_t frames[2];
    CHECK(ads1299_daisy_frame_bytes(variants, 2u) == sizeof(raw));
    CHECK(ads1299_decode_daisy_frame(raw, sizeof(raw), variants, 2u, frames) == ADS1299_OK);
    CHECK(frames[0].variant == ADS1299_VARIANT_4CH && frames[0].frame.channel[0] == 1);
    CHECK(frames[1].variant == ADS1299_VARIANT_6CH && frames[1].frame.channel[0] == 2);
    CHECK(ads1299_read_daisy_frame_continuous(NULL, variants, 2u, frames) == ADS1299_EINVAL);
}

static void test_invalid_chain_rejected(void) {
    ads1299_variant_t bad[1] = {ADS1299_VARIANT_UNKNOWN};
    ads1299_chain_frame_t frame;
    uint8_t raw[3] = {0xC0u, 0u, 0u};
    CHECK(ads1299_daisy_frame_bytes(bad, 1u) == 0u);
    CHECK(ads1299_decode_daisy_frame(raw, sizeof(raw), bad, 1u, &frame) == ADS1299_EINVAL);
}

static void test_parallel_cs_16ch_group_sweep_and_rail_mask(void) {
    sim_chip_t c0 = {.id_byte = 0x3Eu, .base_code = 1000};
    sim_chip_t c1 = {.id_byte = 0x3Eu, .base_code = 2000};
    ads1299_port_t p0 = {.user = &c0, .spi_transfer = sim_spi, .cs_write = noop_cs, .delay_us = noop_delay};
    ads1299_port_t p1 = {.user = &c1, .spi_transfer = sim_spi, .cs_write = noop_cs, .delay_us = noop_delay};
    ads1299_t d0, d1;
    CHECK(ads1299_init(&d0, &p0) == ADS1299_OK);
    CHECK(ads1299_init(&d1, &p1) == ADS1299_OK);

    ads1299_t *devs[2] = {&d0, &d1};
    ads1299_group_t grp;
    CHECK(ads1299_group_init(&grp, devs, 2u) == ADS1299_OK);

    ads1299_device_id_t ids[2];
    CHECK(ads1299_group_probe_ids(&grp, ids) == ADS1299_OK);
    CHECK(ids[0].channel_count == 8u && ids[1].channel_count == 8u);

    CHECK(ads1299_group_command(&grp, ADS1299_CMD_RDATAC) == ADS1299_OK);
    ads1299_frame_t frames[2];
    CHECK(ads1299_group_read_frames_continuous(&grp, frames) == ADS1299_OK);

    int32_t flat[16] = {0};
    size_t count = 0u;
    CHECK(ads1299_group_flatten_channels(&grp, frames, flat, 16u, &count) == ADS1299_OK);
    CHECK(count == 16u);
    CHECK(flat[0] == 1000 && flat[7] == 1007 && flat[8] == 2000 && flat[15] == 2007);

    frames[0].channel[2] = 8388607;
    frames[0].channel[5] = -8388608;
    uint8_t rail_mask = 0u;
    CHECK(ads1299_frame_rail_mask(&frames[0], ADS1299_VARIANT_8CH, 0, &rail_mask) == ADS1299_OK);
    CHECK(rail_mask == ((1u << 2) | (1u << 5)));
}

int main(void) {
    test_mixed_variant_daisy_decode();
    test_invalid_chain_rejected();
    test_parallel_cs_16ch_group_sweep_and_rail_mask();
    puts("ADS1299 multi-device parallel-CS & daisy-chain tests passed");
    return 0;
}
