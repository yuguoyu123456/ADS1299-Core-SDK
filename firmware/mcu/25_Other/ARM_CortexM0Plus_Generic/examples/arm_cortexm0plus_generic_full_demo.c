/*
 * ============================================================================
 * ARM_CortexM0Plus_Generic Complete ADS1299 End-to-End Application Demo
 * ============================================================================
 * Vendor       : ARM Generic
 * Device       : ARM_CortexM0Plus_Generic
 * Architecture : Arm Cortex-M0+
 * Target Board : Select an official Cortex-M0+ evaluation board
 * Official SDK : CMSIS device pack supplied by silicon vendor
 *
 * This demo implements the full 6-stage ADS1299 bring-up and EEG acquisition
 * workflow on top of the shared portable core driver, packet encoder, and
 * non-blocking transport contract:
 *   Stage 1: Hardware reset, SDATAC, and ID register probe (4/6/8-ch detect)
 *   Stage 2: Internal test-signal verification (min/max/peak-to-peak counts)
 *   Stage 3: Input-short noise-floor diagnostic (offset and peak-to-peak uV)
 *   Stage 4: 250-SPS 24x-gain normal EEG configuration & status/LOFF decode
 *   Stage 5: Decoupled fixed-depth ring buffer + canonical 49-byte CRC-16
 *            packet streaming via ads1299_transport_send()
 *   Stage 6: Clean STOP + SDATAC shutdown and structured diagnostic report
 *
 * Host self-test build & run (no hardware required, uses built-in SPI Mode-1
 * virtual ADS1299-8 simulator):
 *   gcc -std=c11 -Wall -Wextra -Werror -DADS1299_DEMO_HOST_SIMULATION \
 *       -I firmware/core_driver/ads1299 \
 *       -I firmware/common/data_packet \
 *       -I firmware/transport \
 *       -I ads1299_port \
 *       examples/arm_cortexm0plus_generic_full_demo.c \
 *       ads1299_port/ads1299_spi.c ads1299_port/ads1299_gpio.c \
 *       ads1299_port/ads1299_drdy.c \
 *       firmware/core_driver/ads1299/ads1299.c \
 *       firmware/core_driver/ads1299/ads1299_frame.c \
 *       firmware/core_driver/ads1299/ads1299_model.c \
 *       firmware/core_driver/ads1299/ads1299_multi.c \
 *       firmware/common/data_packet/ads1299_packet.c \
 *       firmware/transport/ads1299_transport.c \
 *       -o arm_cortexm0plus_generic_full_demo && ./arm_cortexm0plus_generic_full_demo
 * ============================================================================
 */

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "ads1299.h"
#include "ads1299_packet.h"
#include "ads1299_spi.h"
#include "ads1299_transport.h"

#if defined(ADS1299_DEMO_HOST_SIMULATION)
#include <stdio.h>
#endif

#define ARM_CORTEXM0PLUS_GENERIC_DEMO_RING_DEPTH        32u
#define ARM_CORTEXM0PLUS_GENERIC_DEMO_DIAG_FRAMES       16u
#define ARM_CORTEXM0PLUS_GENERIC_DEMO_DEFAULT_EEG_N     64u
#define ARM_CORTEXM0PLUS_GENERIC_DEMO_DRDY_TIMEOUT_US   500000u
#define ARM_CORTEXM0PLUS_GENERIC_DEMO_DRDY_POLL_US      100u
#define ARM_CORTEXM0PLUS_GENERIC_DEMO_SAMPLE_PERIOD_US  4000u /* 250 SPS nominal */

typedef struct {
    int32_t min_counts;
    int32_t max_counts;
    int64_t sum_counts;
    uint32_t samples;
} arm_cortexm0plus_generic_ch_stats_t;

typedef struct {
    ads1299_device_id_t identity;
    ads1299_frame_status_t last_status;
    arm_cortexm0plus_generic_ch_stats_t internal_test[ADS1299_CHANNEL_COUNT];
    arm_cortexm0plus_generic_ch_stats_t input_short[ADS1299_CHANNEL_COUNT];
    arm_cortexm0plus_generic_ch_stats_t eeg_stream[ADS1299_CHANNEL_COUNT];
    uint32_t frames_captured;
    uint32_t packets_sent;
    uint32_t ring_dropped;
    uint32_t invalid_headers;
    int last_error_stage;
} arm_cortexm0plus_generic_demo_report_t;

typedef struct {
    ads1299_frame_t slots[ARM_CORTEXM0PLUS_GENERIC_DEMO_RING_DEPTH];
    uint32_t timestamps_us[ARM_CORTEXM0PLUS_GENERIC_DEMO_RING_DEPTH];
    uint8_t head;
    uint8_t tail;
    uint8_t count;
    uint32_t dropped;
} arm_cortexm0plus_generic_frame_ring_t;

static void stats_reset(arm_cortexm0plus_generic_ch_stats_t stats[ADS1299_CHANNEL_COUNT])
{
    for (uint8_t ch = 0u; ch < ADS1299_CHANNEL_COUNT; ++ch) {
        stats[ch].min_counts = INT32_MAX;
        stats[ch].max_counts = INT32_MIN;
        stats[ch].sum_counts = 0;
        stats[ch].samples = 0u;
    }
}

static void stats_update(arm_cortexm0plus_generic_ch_stats_t stats[ADS1299_CHANNEL_COUNT],
                         const ads1299_frame_t *frame,
                         uint8_t channel_count)
{
    for (uint8_t ch = 0u; ch < channel_count && ch < ADS1299_CHANNEL_COUNT; ++ch) {
        int32_t v = frame->channel[ch];
        if (v < stats[ch].min_counts) stats[ch].min_counts = v;
        if (v > stats[ch].max_counts) stats[ch].max_counts = v;
        stats[ch].sum_counts += (int64_t)v;
        stats[ch].samples++;
    }
}

static int ring_push(arm_cortexm0plus_generic_frame_ring_t *ring,
                     const ads1299_frame_t *frame,
                     uint32_t timestamp_us)
{
    if (!ring || !frame) return -1;
    if (ring->count >= ARM_CORTEXM0PLUS_GENERIC_DEMO_RING_DEPTH) {
        ring->dropped++;
        return 1;
    }
    ring->slots[ring->head] = *frame;
    ring->timestamps_us[ring->head] = timestamp_us;
    ring->head = (uint8_t)((ring->head + 1u) % ARM_CORTEXM0PLUS_GENERIC_DEMO_RING_DEPTH);
    ring->count++;
    return 0;
}

static int ring_pop(arm_cortexm0plus_generic_frame_ring_t *ring,
                    ads1299_frame_t *out_frame,
                    uint32_t *out_ts)
{
    if (!ring || !out_frame || !out_ts) return -1;
    if (ring->count == 0u) return 1;
    *out_frame = ring->slots[ring->tail];
    *out_ts = ring->timestamps_us[ring->tail];
    ring->tail = (uint8_t)((ring->tail + 1u) % ARM_CORTEXM0PLUS_GENERIC_DEMO_RING_DEPTH);
    ring->count--;
    return 0;
}

static int clean_stop(ads1299_t *dev)
{
    int rc = 0;
    if (ads1299_stop(dev) != ADS1299_OK) rc = -1;
    if (ads1299_sdatac(dev) != ADS1299_OK) rc = -1;
    return rc;
}

static double counts_to_uv(int32_t counts, double vref_v, double gain)
{
    return ((double)counts * (vref_v / (gain * 8388608.0))) * 1e6;
}

static int capture_diagnostic_window(ads1299_t *dev,
                                     uint8_t channel_count,
                                     uint32_t frame_count,
                                     arm_cortexm0plus_generic_ch_stats_t stats[ADS1299_CHANNEL_COUNT],
                                     arm_cortexm0plus_generic_demo_report_t *report)
{
    ads1299_frame_t frame;
    ads1299_frame_status_t status;
    ads1299_variant_t variant = (ads1299_variant_t)channel_count;

    stats_reset(stats);
    if (ads1299_rdatac(dev) != ADS1299_OK) return -1;
    if (ads1299_start(dev) != ADS1299_OK) {
        (void)ads1299_sdatac(dev);
        return -2;
    }

    for (uint32_t i = 0u; i < frame_count; ++i) {
        if (ads1299_wait_drdy(dev, ARM_CORTEXM0PLUS_GENERIC_DEMO_DRDY_TIMEOUT_US,
                              ARM_CORTEXM0PLUS_GENERIC_DEMO_DRDY_POLL_US) != ADS1299_OK) {
            (void)clean_stop(dev);
            return -3;
        }
        if (ads1299_read_frame_continuous(dev, &frame) != ADS1299_OK) {
            (void)clean_stop(dev);
            return -4;
        }
        if (ads1299_decode_frame_status(frame.status, variant, &status) == ADS1299_OK) {
            report->last_status = status;
            if (!status.header_valid) {
                report->invalid_headers++;
            }
        }
        stats_update(stats, &frame, channel_count);
    }

    return clean_stop(dev);
}

/*
 * Portable full-pipeline entry point for ARM_CortexM0Plus_Generic.
 * Pass any initialized ads1299_platform_hal_t and optional ads1299_transport_t.
 * Returns 0 when all 6 stages succeed.
 */
int arm_cortexm0plus_generic_run_full_demo(const ads1299_platform_hal_t *hal,
                         const ads1299_transport_t *transport,
                         uint32_t eeg_frames,
                         arm_cortexm0plus_generic_demo_report_t *out_report)
{
    ads1299_mcu_port_t mcu;
    ads1299_port_t port;
    ads1299_t dev;
    ads1299_frame_t frame;
    ads1299_frame_status_t st_dec;
    arm_cortexm0plus_generic_frame_ring_t ring;
    arm_cortexm0plus_generic_demo_report_t local_report;
    arm_cortexm0plus_generic_demo_report_t *rep = out_report ? out_report : &local_report;
    uint32_t seq = 0u;

    memset(rep, 0, sizeof(*rep));
    memset(&ring, 0, sizeof(ring));
    if (!hal) {
        rep->last_error_stage = 1;
        return -1;
    }

    /* Stage 1: Port bind, hardware reset, SDATAC, and device ID verification. */
    if (ads1299_mcu_port_init(&mcu, hal) != 0) {
        rep->last_error_stage = 1;
        return -2;
    }
    port = ads1299_mcu_make_port(&mcu);
    if (ads1299_init(&dev, &port) != ADS1299_OK ||
        ads1299_hardware_reset(&dev) != ADS1299_OK ||
        ads1299_sdatac(&dev) != ADS1299_OK ||
        ads1299_read_device_id(&dev, &rep->identity) != ADS1299_OK ||
        !rep->identity.is_ads1299_family ||
        rep->identity.channel_count == 0u) {
        rep->last_error_stage = 1;
        return -3;
    }

    /* Stage 2: Internal test-signal verification (Gain=24, fCLK/2^21). */
    if (ads1299_configure_internal_test(&dev, ADS1299_GAIN_24, 0,
                                        ADS1299_TEST_FREQ_FCLK_DIV_2_21) != ADS1299_OK ||
        capture_diagnostic_window(&dev, rep->identity.channel_count,
                                  ARM_CORTEXM0PLUS_GENERIC_DEMO_DIAG_FRAMES,
                                  rep->internal_test, rep) != 0) {
        rep->last_error_stage = 2;
        return -4;
    }

    /* Stage 3: Input-short noise-floor diagnostic (Gain=24). */
    if (ads1299_configure_input_short_test(&dev, ADS1299_GAIN_24) != ADS1299_OK ||
        capture_diagnostic_window(&dev, rep->identity.channel_count,
                                  ARM_CORTEXM0PLUS_GENERIC_DEMO_DIAG_FRAMES,
                                  rep->input_short, rep) != 0) {
        rep->last_error_stage = 3;
        return -5;
    }

    /* Stage 4: Configure 250-SPS normal EEG acquisition on active channels. */
    if (ads1299_set_data_rate(&dev, ADS1299_DR_250SPS) != ADS1299_OK) {
        rep->last_error_stage = 4;
        return -6;
    }
    for (uint8_t ch = 1u; ch <= rep->identity.channel_count; ++ch) {
        if (ads1299_set_channel(&dev, ch, ADS1299_GAIN_24,
                                ADS1299_MUX_NORMAL, 0, 0) != ADS1299_OK) {
            rep->last_error_stage = 4;
            return -7;
        }
    }

    /* Stage 5: Decoupled ring-buffer acquisition + 49-byte CRC packet stream. */
    stats_reset(rep->eeg_stream);
    if (ads1299_rdatac(&dev) != ADS1299_OK) {
        rep->last_error_stage = 5;
        return -8;
    }
    if (ads1299_start(&dev) != ADS1299_OK) {
        (void)ads1299_sdatac(&dev);
        rep->last_error_stage = 5;
        return -9;
    }

    for (uint32_t i = 0u; i < eeg_frames; ++i) {
        uint32_t ts_us = i * ARM_CORTEXM0PLUS_GENERIC_DEMO_SAMPLE_PERIOD_US;
        if (ads1299_wait_drdy(&dev, ARM_CORTEXM0PLUS_GENERIC_DEMO_DRDY_TIMEOUT_US,
                              ARM_CORTEXM0PLUS_GENERIC_DEMO_DRDY_POLL_US) != ADS1299_OK) {
            (void)clean_stop(&dev);
            rep->last_error_stage = 5;
            return -10;
        }
        if (ads1299_read_frame_continuous(&dev, &frame) != ADS1299_OK) {
            (void)clean_stop(&dev);
            rep->last_error_stage = 5;
            return -11;
        }
        rep->frames_captured++;
        if (ads1299_decode_frame_status(frame.status,
                                        (ads1299_variant_t)rep->identity.channel_count,
                                        &st_dec) == ADS1299_OK) {
            rep->last_status = st_dec;
            if (!st_dec.header_valid) rep->invalid_headers++;
        }
        stats_update(rep->eeg_stream, &frame, rep->identity.channel_count);
        (void)ring_push(&ring, &frame, ts_us);

        /* Drain ring buffer outside the SPI capture path. */
        ads1299_frame_t tx_frame;
        uint32_t tx_ts = 0u;
        while (ring_pop(&ring, &tx_frame, &tx_ts) == 0) {
            uint8_t pkt[ADS1299_PACKET_SIZE];
            uint8_t flags = (ring.dropped > 0u) ? 0x01u : 0x00u;
            size_t len = ads1299_packet_encode(pkt, sizeof(pkt), flags,
                                               seq++, tx_ts,
                                               tx_frame.status,
                                               tx_frame.channel);
            if (len != ADS1299_PACKET_SIZE) {
                (void)clean_stop(&dev);
                rep->last_error_stage = 5;
                return -12;
            }
            if (transport && transport->write) {
                if (ads1299_transport_send(transport, pkt, len) == ADS1299_TRANSPORT_OK) {
                    rep->packets_sent++;
                }
            } else {
                rep->packets_sent++;
            }
        }
    }

    /* Stage 6: Clean shutdown and final report. */
    rep->ring_dropped = ring.dropped;
    if (clean_stop(&dev) != 0) {
        rep->last_error_stage = 6;
        return -13;
    }
    return 0;
}

#if defined(ADS1299_DEMO_HOST_SIMULATION)
/* ============================================================================
 * Built-in virtual ADS1299-8 SPI slave for host verification without hardware
 * ============================================================================ */
typedef struct {
    uint8_t regs[ADS1299_REGISTER_COUNT];
    uint8_t rdatac;
    uint8_t converting;
    uint32_t frame_index;
    uint8_t pending_rreg;
    uint8_t rreg_addr;
    uint8_t rreg_left;
    uint8_t pending_wreg;
    uint8_t wreg_addr;
    uint8_t wreg_left;
    uint8_t cmd_state;
} sim_ads1299_t;

typedef struct {
    uint32_t valid_packets;
    uint32_t invalid_packets;
} sim_sink_t;

static void sim_init(sim_ads1299_t *s)
{
    memset(s, 0, sizeof(*s));
    s->regs[0x00] = 0x3Eu; /* ADS1299-8 canonical ID */
    s->regs[0x01] = 0x96u; /* CONFIG1 default (250 SPS) */
    s->regs[0x02] = 0xC0u; /* CONFIG2 default */
    s->regs[0x03] = 0x60u; /* CONFIG3 default */
    s->rdatac = 1u;
}

static void encode_i24_be(uint8_t out[3], int32_t val)
{
    uint32_t u = (uint32_t)val;
    out[0] = (uint8_t)((u >> 16) & 0xFFu);
    out[1] = (uint8_t)((u >> 8) & 0xFFu);
    out[2] = (uint8_t)(u & 0xFFu);
}

static int sim_spi_transfer(void *user, const uint8_t *tx, uint8_t *rx, size_t len)
{
    sim_ads1299_t *s = (sim_ads1299_t *)user;
    if (!s || len == 0u) return -1;

    /* Continuous 27-byte frame read when converting in RDATAC mode. */
    if (s->rdatac && s->converting && len == 27u && rx != NULL) {
        uint8_t mux = (uint8_t)(s->regs[0x05] & 0x07u);
        rx[0] = 0xC0u;
        rx[1] = 0x00u;
        rx[2] = 0x00u;
        for (uint8_t ch = 0u; ch < 8u; ++ch) {
            int32_t sample = 0;
            if (mux == 0x05u) {
                /* Internal test square wave (~1.875 mV equivalent) */
                sample = ((s->frame_index / 4u) & 1u) ? 80000 : -80000;
            } else if (mux == 0x01u) {
                /* Input-short low-noise baseline (+/- ~0.5 uV) */
                sample = (int32_t)((s->frame_index + ch) % 5u) - 2;
            } else {
                /* Synthetic 10 Hz alpha-like deterministic wave across 8 channels */
                static const int32_t lut[8] = {0, 1414, 2000, 1414, 0, -1414, -2000, -1414};
                sample = lut[(s->frame_index + ch) & 7u] + (int32_t)(ch * 50);
            }
            encode_i24_be(&rx[3u + (size_t)ch * 3u], sample);
        }
        s->frame_index++;
        return 0;
    }

    /* Command / RREG / WREG interpreter. */
    for (size_t i = 0u; i < len; ++i) {
        uint8_t b = tx ? tx[i] : 0x00u;
        uint8_t out = 0x00u;
        if (s->cmd_state == 1u) {
            s->rreg_left = (uint8_t)(b + 1u);
            s->pending_rreg = 1u;
            s->cmd_state = 0u;
        } else if (s->cmd_state == 2u) {
            s->wreg_left = (uint8_t)(b + 1u);
            s->pending_wreg = 1u;
            s->cmd_state = 0u;
        } else if (s->pending_rreg && s->rreg_left > 0u) {
            out = (s->rreg_addr < ADS1299_REGISTER_COUNT) ? s->regs[s->rreg_addr] : 0x00u;
            s->rreg_addr++;
            s->rreg_left--;
            if (s->rreg_left == 0u) s->pending_rreg = 0u;
        } else if (s->pending_wreg && s->wreg_left > 0u) {
            if (s->wreg_addr > 0u && s->wreg_addr < ADS1299_REGISTER_COUNT) {
                s->regs[s->wreg_addr] = b;
            }
            s->wreg_addr++;
            s->wreg_left--;
            if (s->wreg_left == 0u) s->pending_wreg = 0u;
        } else {
            if (b == 0x11u) s->rdatac = 0u;
            else if (b == 0x10u) s->rdatac = 1u;
            else if (b == 0x08u) s->converting = 1u;
            else if (b == 0x0Au) s->converting = 0u;
            else if (b == 0x06u) sim_init(s);
            else if ((b & 0xE0u) == 0x20u) {
                s->rreg_addr = (uint8_t)(b & 0x1Fu);
                s->cmd_state = 1u;
            } else if ((b & 0xE0u) == 0x40u) {
                s->wreg_addr = (uint8_t)(b & 0x1Fu);
                s->cmd_state = 2u;
            }
        }
        if (rx) rx[i] = out;
    }
    return 0;
}

static void sim_pin_write(void *user, ads1299_platform_pin_t pin, int level)
{
    sim_ads1299_t *s = (sim_ads1299_t *)user;
    if (!s) return;
    if (pin == ADS1299_PIN_RESET && level == 0) sim_init(s);
    if (pin == ADS1299_PIN_START) s->converting = (uint8_t)(level ? 1u : 0u);
}

static int sim_pin_read(void *user, ads1299_platform_pin_t pin)
{
    sim_ads1299_t *s = (sim_ads1299_t *)user;
    if (s && pin == ADS1299_PIN_DRDY && s->converting) return 0; /* Active-low DRDY ready */
    return 1;
}

static void sim_delay_us(void *user, uint32_t us)
{
    (void)user;
    (void)us;
}

static size_t sim_transport_write(void *user, const uint8_t *data, size_t len)
{
    sim_sink_t *sink = (sim_sink_t *)user;
    if (!sink || !data || len == 0u) return 0u;
    if (ads1299_packet_validate(data, len) == 1) {
        sink->valid_packets++;
    } else {
        sink->invalid_packets++;
    }
    return len;
}

int main(void)
{
    sim_ads1299_t sim;
    sim_sink_t sink = {0u, 0u};
    arm_cortexm0plus_generic_demo_report_t report;

    sim_init(&sim);
    ads1299_platform_hal_t hal = {
        .user = &sim,
        .spi_transfer = sim_spi_transfer,
        .pin_write = sim_pin_write,
        .pin_read = sim_pin_read,
        .delay_us = sim_delay_us,
    };
    ads1299_transport_t tr = {
        .user = &sink,
        .kind = ADS1299_TRANSPORT_UART,
        .write = sim_transport_write,
        .flush = NULL,
        .max_chunk = 0u,
    };

    int rc = arm_cortexm0plus_generic_run_full_demo(&hal, &tr, ARM_CORTEXM0PLUS_GENERIC_DEMO_DEFAULT_EEG_N, &report);
    if (rc != 0 || sink.invalid_packets != 0u ||
        sink.valid_packets != ARM_CORTEXM0PLUS_GENERIC_DEMO_DEFAULT_EEG_N ||
        report.invalid_headers != 0u) {
        fprintf(stderr, "ARM_CortexM0Plus_Generic full demo FAILED: rc=%d stage=%d valid=%u invalid=%u\n",
                rc, report.last_error_stage, sink.valid_packets, sink.invalid_packets);
        return 1;
    }

    double test_pp_uv = counts_to_uv(
        report.internal_test[0].max_counts - report.internal_test[0].min_counts, 4.5, 24.0);
    double short_pp_uv = counts_to_uv(
        report.input_short[0].max_counts - report.input_short[0].min_counts, 4.5, 24.0);
    printf("ARM_CortexM0Plus_Generic full demo PASS: id=0x%02X ch=%u test_ch1_pp=%.2fuV short_ch1_pp=%.2fuV "
           "eeg_frames=%u crc_packets=%u dropped=%u\n",
           report.identity.raw, report.identity.channel_count,
           test_pp_uv, short_pp_uv,
           report.frames_captured, report.packets_sent, report.ring_dropped);
    return 0;
}
#else
#include "board_ads1299_binding.h"

int main(void)
{
    ads1299_platform_hal_t hal;
    arm_cortexm0plus_generic_demo_report_t report;

    arm_cortexm0plus_generic_ads1299_board_config_t cfg = arm_cortexm0plus_generic_ads1299_board_config_default();
    if (arm_cortexm0plus_generic_ads1299_make_hal(&cfg, &hal) != ARM_CORTEXM0PLUS_GENERIC_ADS1299_BIND_OK) {
        return 1;
    }
    /* Supply an application UART/USB/BLE/Ethernet ads1299_transport_t as 2nd arg. */
    return (arm_cortexm0plus_generic_run_full_demo(&hal, NULL, ARM_CORTEXM0PLUS_GENERIC_DEMO_DEFAULT_EEG_N, &report) == 0) ? 0 : 2;
}
#endif
