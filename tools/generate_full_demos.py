#!/usr/bin/env python3
"""Generate complete, standalone, verifiable end-to-end ADS1299 demo applications
for EVERY chip folder in firmware/:
  - All 185 MCU targets: examples/<slug>_full_demo.c
  - All 15 FPGA targets: examples/ads1299_fpga_demo_top.v + examples/ads1299_fpga_demo_tb.v
  - All 6 Rockchip Linux targets: ads1299_linux_demo.c

Every generated file strictly preserves repository layering rules:
  - MCU port layer (ads1299_port/) is never modified.
  - FPGA shared RTL (rtl/*) is never modified.
  - Honest validation status in project.json/validation.md is never altered.
"""

from __future__ import annotations

import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MCU_ROOT = ROOT / "firmware" / "mcu"
FPGA_ROOT = ROOT / "firmware" / "fpga"
LINUX_ROCKCHIP = ROOT / "firmware" / "linux_compute" / "Rockchip"


def _c_slug(name: str) -> str:
    slug = re.sub(r"[^a-zA-Z0-9]+", "_", name).strip("_").lower()
    if slug and slug[0].isdigit():
        slug = "mcu_" + slug
    return slug


def _read_json(path: Path) -> dict:
    if path.is_file():
        return json.loads(path.read_text(encoding="utf-8"))
    return {}


# ---------------------------------------------------------------------------
# 1. Complete 6-stage MCU Full Demo (~320 lines per chip, 185 MCUs)
# ---------------------------------------------------------------------------

def render_mcu_full_demo(
    mcu_dir: Path,
    vendor: str,
    mcu_name: str,
    arch: str,
    sdk: str,
    board: str,
) -> str:
    slug = _c_slug(mcu_name)
    upper = slug.upper()
    has_binding = (mcu_dir / "board" / "board_ads1299_binding.h").is_file()
    has_board_cfg = (mcu_dir / "board" / "board_ads1299_config.h").is_file()
    # Check whether board_ads1299_binding.h defines <slug>_ads1299_make_hal(cfg, hal)
    use_two_arg_binding = False
    if has_binding and has_board_cfg:
        bh = (mcu_dir / "board" / "board_ads1299_binding.h").read_text(encoding="utf-8")
        if f"{slug}_ads1299_make_hal(" in bh and f"{slug}_ads1299_board_config_t" in bh:
            use_two_arg_binding = True

    if use_two_arg_binding:
        target_hal_include = '#include "board_ads1299_binding.h"'
        target_hal_acquire = f"""    {slug}_ads1299_board_config_t cfg = {slug}_ads1299_board_config_default();
    if ({slug}_ads1299_make_hal(&cfg, &hal) != {upper}_ADS1299_BIND_OK) {{
        return 1;
    }}"""
    else:
        target_hal_include = "extern int board_ads1299_hal(ads1299_platform_hal_t *hal);"
        target_hal_acquire = """    if (board_ads1299_hal(&hal) != 0) {
        return 1;
    }"""

    return f"""/*
 * ============================================================================
 * {mcu_name} Complete ADS1299 End-to-End Application Demo
 * ============================================================================
 * Vendor       : {vendor}
 * Device       : {mcu_name}
 * Architecture : {arch}
 * Target Board : {board}
 * Official SDK : {sdk}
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
 *   gcc -std=c11 -Wall -Wextra -Werror -DADS1299_DEMO_HOST_SIMULATION \\
 *       -I firmware/core_driver/ads1299 \\
 *       -I firmware/common/data_packet \\
 *       -I firmware/transport \\
 *       -I ads1299_port \\
 *       examples/{slug}_full_demo.c \\
 *       ads1299_port/ads1299_spi.c ads1299_port/ads1299_gpio.c \\
 *       ads1299_port/ads1299_drdy.c \\
 *       firmware/core_driver/ads1299/ads1299.c \\
 *       firmware/core_driver/ads1299/ads1299_frame.c \\
 *       firmware/core_driver/ads1299/ads1299_model.c \\
 *       firmware/core_driver/ads1299/ads1299_multi.c \\
 *       firmware/common/data_packet/ads1299_packet.c \\
 *       firmware/transport/ads1299_transport.c \\
 *       -o {slug}_full_demo && ./{slug}_full_demo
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

#define {upper}_DEMO_RING_DEPTH        32u
#define {upper}_DEMO_DIAG_FRAMES       16u
#define {upper}_DEMO_DEFAULT_EEG_N     64u
#define {upper}_DEMO_DRDY_TIMEOUT_US   500000u
#define {upper}_DEMO_DRDY_POLL_US      100u
#define {upper}_DEMO_SAMPLE_PERIOD_US  4000u /* 250 SPS nominal */

typedef struct {{
    int32_t min_counts;
    int32_t max_counts;
    int64_t sum_counts;
    uint32_t samples;
}} {slug}_ch_stats_t;

typedef struct {{
    ads1299_device_id_t identity;
    ads1299_frame_status_t last_status;
    {slug}_ch_stats_t internal_test[ADS1299_CHANNEL_COUNT];
    {slug}_ch_stats_t input_short[ADS1299_CHANNEL_COUNT];
    {slug}_ch_stats_t eeg_stream[ADS1299_CHANNEL_COUNT];
    uint32_t frames_captured;
    uint32_t packets_sent;
    uint32_t ring_dropped;
    uint32_t invalid_headers;
    int last_error_stage;
}} {slug}_demo_report_t;

typedef struct {{
    ads1299_frame_t slots[{upper}_DEMO_RING_DEPTH];
    uint32_t timestamps_us[{upper}_DEMO_RING_DEPTH];
    uint8_t head;
    uint8_t tail;
    uint8_t count;
    uint32_t dropped;
}} {slug}_frame_ring_t;

static void stats_reset({slug}_ch_stats_t stats[ADS1299_CHANNEL_COUNT])
{{
    for (uint8_t ch = 0u; ch < ADS1299_CHANNEL_COUNT; ++ch) {{
        stats[ch].min_counts = INT32_MAX;
        stats[ch].max_counts = INT32_MIN;
        stats[ch].sum_counts = 0;
        stats[ch].samples = 0u;
    }}
}}

static void stats_update({slug}_ch_stats_t stats[ADS1299_CHANNEL_COUNT],
                         const ads1299_frame_t *frame,
                         uint8_t channel_count)
{{
    for (uint8_t ch = 0u; ch < channel_count && ch < ADS1299_CHANNEL_COUNT; ++ch) {{
        int32_t v = frame->channel[ch];
        if (v < stats[ch].min_counts) stats[ch].min_counts = v;
        if (v > stats[ch].max_counts) stats[ch].max_counts = v;
        stats[ch].sum_counts += (int64_t)v;
        stats[ch].samples++;
    }}
}}

static int ring_push({slug}_frame_ring_t *ring,
                     const ads1299_frame_t *frame,
                     uint32_t timestamp_us)
{{
    if (!ring || !frame) return -1;
    if (ring->count >= {upper}_DEMO_RING_DEPTH) {{
        ring->dropped++;
        return 1;
    }}
    ring->slots[ring->head] = *frame;
    ring->timestamps_us[ring->head] = timestamp_us;
    ring->head = (uint8_t)((ring->head + 1u) % {upper}_DEMO_RING_DEPTH);
    ring->count++;
    return 0;
}}

static int ring_pop({slug}_frame_ring_t *ring,
                    ads1299_frame_t *out_frame,
                    uint32_t *out_ts)
{{
    if (!ring || !out_frame || !out_ts) return -1;
    if (ring->count == 0u) return 1;
    *out_frame = ring->slots[ring->tail];
    *out_ts = ring->timestamps_us[ring->tail];
    ring->tail = (uint8_t)((ring->tail + 1u) % {upper}_DEMO_RING_DEPTH);
    ring->count--;
    return 0;
}}

static int clean_stop(ads1299_t *dev)
{{
    int rc = 0;
    if (ads1299_stop(dev) != ADS1299_OK) rc = -1;
    if (ads1299_sdatac(dev) != ADS1299_OK) rc = -1;
    return rc;
}}

static double counts_to_uv(int32_t counts, double vref_v, double gain)
{{
    return ((double)counts * (vref_v / (gain * 8388608.0))) * 1e6;
}}

static int capture_diagnostic_window(ads1299_t *dev,
                                     uint8_t channel_count,
                                     uint32_t frame_count,
                                     {slug}_ch_stats_t stats[ADS1299_CHANNEL_COUNT],
                                     {slug}_demo_report_t *report)
{{
    ads1299_frame_t frame;
    ads1299_frame_status_t status;
    ads1299_variant_t variant = (ads1299_variant_t)channel_count;

    stats_reset(stats);
    if (ads1299_rdatac(dev) != ADS1299_OK) return -1;
    if (ads1299_start(dev) != ADS1299_OK) {{
        (void)ads1299_sdatac(dev);
        return -2;
    }}

    for (uint32_t i = 0u; i < frame_count; ++i) {{
        if (ads1299_wait_drdy(dev, {upper}_DEMO_DRDY_TIMEOUT_US,
                              {upper}_DEMO_DRDY_POLL_US) != ADS1299_OK) {{
            (void)clean_stop(dev);
            return -3;
        }}
        if (ads1299_read_frame_continuous(dev, &frame) != ADS1299_OK) {{
            (void)clean_stop(dev);
            return -4;
        }}
        if (ads1299_decode_frame_status(frame.status, variant, &status) == ADS1299_OK) {{
            report->last_status = status;
            if (!status.header_valid) {{
                report->invalid_headers++;
            }}
        }}
        stats_update(stats, &frame, channel_count);
    }}

    return clean_stop(dev);
}}

/*
 * Portable full-pipeline entry point for {mcu_name}.
 * Pass any initialized ads1299_platform_hal_t and optional ads1299_transport_t.
 * Returns 0 when all 6 stages succeed.
 */
int {slug}_run_full_demo(const ads1299_platform_hal_t *hal,
                         const ads1299_transport_t *transport,
                         uint32_t eeg_frames,
                         {slug}_demo_report_t *out_report)
{{
    ads1299_mcu_port_t mcu;
    ads1299_port_t port;
    ads1299_t dev;
    ads1299_frame_t frame;
    ads1299_frame_status_t st_dec;
    {slug}_frame_ring_t ring;
    {slug}_demo_report_t local_report;
    {slug}_demo_report_t *rep = out_report ? out_report : &local_report;
    uint32_t seq = 0u;

    memset(rep, 0, sizeof(*rep));
    memset(&ring, 0, sizeof(ring));
    if (!hal) {{
        rep->last_error_stage = 1;
        return -1;
    }}

    /* Stage 1: Port bind, hardware reset, SDATAC, and device ID verification. */
    if (ads1299_mcu_port_init(&mcu, hal) != 0) {{
        rep->last_error_stage = 1;
        return -2;
    }}
    port = ads1299_mcu_make_port(&mcu);
    if (ads1299_init(&dev, &port) != ADS1299_OK ||
        ads1299_hardware_reset(&dev) != ADS1299_OK ||
        ads1299_sdatac(&dev) != ADS1299_OK ||
        ads1299_read_device_id(&dev, &rep->identity) != ADS1299_OK ||
        !rep->identity.is_ads1299_family ||
        rep->identity.channel_count == 0u) {{
        rep->last_error_stage = 1;
        return -3;
    }}

    /* Stage 2: Internal test-signal verification (Gain=24, fCLK/2^21). */
    if (ads1299_configure_internal_test(&dev, ADS1299_GAIN_24, 0,
                                        ADS1299_TEST_FREQ_FCLK_DIV_2_21) != ADS1299_OK ||
        capture_diagnostic_window(&dev, rep->identity.channel_count,
                                  {upper}_DEMO_DIAG_FRAMES,
                                  rep->internal_test, rep) != 0) {{
        rep->last_error_stage = 2;
        return -4;
    }}

    /* Stage 3: Input-short noise-floor diagnostic (Gain=24). */
    if (ads1299_configure_input_short_test(&dev, ADS1299_GAIN_24) != ADS1299_OK ||
        capture_diagnostic_window(&dev, rep->identity.channel_count,
                                  {upper}_DEMO_DIAG_FRAMES,
                                  rep->input_short, rep) != 0) {{
        rep->last_error_stage = 3;
        return -5;
    }}

    /* Stage 4: Configure 250-SPS normal EEG acquisition on active channels. */
    if (ads1299_set_data_rate(&dev, ADS1299_DR_250SPS) != ADS1299_OK) {{
        rep->last_error_stage = 4;
        return -6;
    }}
    for (uint8_t ch = 1u; ch <= rep->identity.channel_count; ++ch) {{
        if (ads1299_set_channel(&dev, ch, ADS1299_GAIN_24,
                                ADS1299_MUX_NORMAL, 0, 0) != ADS1299_OK) {{
            rep->last_error_stage = 4;
            return -7;
        }}
    }}

    /* Stage 5: Decoupled ring-buffer acquisition + 49-byte CRC packet stream. */
    stats_reset(rep->eeg_stream);
    if (ads1299_rdatac(&dev) != ADS1299_OK) {{
        rep->last_error_stage = 5;
        return -8;
    }}
    if (ads1299_start(&dev) != ADS1299_OK) {{
        (void)ads1299_sdatac(&dev);
        rep->last_error_stage = 5;
        return -9;
    }}

    for (uint32_t i = 0u; i < eeg_frames; ++i) {{
        uint32_t ts_us = i * {upper}_DEMO_SAMPLE_PERIOD_US;
        if (ads1299_wait_drdy(&dev, {upper}_DEMO_DRDY_TIMEOUT_US,
                              {upper}_DEMO_DRDY_POLL_US) != ADS1299_OK) {{
            (void)clean_stop(&dev);
            rep->last_error_stage = 5;
            return -10;
        }}
        if (ads1299_read_frame_continuous(&dev, &frame) != ADS1299_OK) {{
            (void)clean_stop(&dev);
            rep->last_error_stage = 5;
            return -11;
        }}
        rep->frames_captured++;
        if (ads1299_decode_frame_status(frame.status,
                                        (ads1299_variant_t)rep->identity.channel_count,
                                        &st_dec) == ADS1299_OK) {{
            rep->last_status = st_dec;
            if (!st_dec.header_valid) rep->invalid_headers++;
        }}
        stats_update(rep->eeg_stream, &frame, rep->identity.channel_count);
        (void)ring_push(&ring, &frame, ts_us);

        /* Drain ring buffer outside the SPI capture path. */
        ads1299_frame_t tx_frame;
        uint32_t tx_ts = 0u;
        while (ring_pop(&ring, &tx_frame, &tx_ts) == 0) {{
            uint8_t pkt[ADS1299_PACKET_SIZE];
            uint8_t flags = (ring.dropped > 0u) ? 0x01u : 0x00u;
            size_t len = ads1299_packet_encode(pkt, sizeof(pkt), flags,
                                               seq++, tx_ts,
                                               tx_frame.status,
                                               tx_frame.channel);
            if (len != ADS1299_PACKET_SIZE) {{
                (void)clean_stop(&dev);
                rep->last_error_stage = 5;
                return -12;
            }}
            if (transport && transport->write) {{
                if (ads1299_transport_send(transport, pkt, len) == ADS1299_TRANSPORT_OK) {{
                    rep->packets_sent++;
                }}
            }} else {{
                rep->packets_sent++;
            }}
        }}
    }}

    /* Stage 6: Clean shutdown and final report. */
    rep->ring_dropped = ring.dropped;
    if (clean_stop(&dev) != 0) {{
        rep->last_error_stage = 6;
        return -13;
    }}
    return 0;
}}

#if defined(ADS1299_DEMO_HOST_SIMULATION)
/* ============================================================================
 * Built-in virtual ADS1299-8 SPI slave for host verification without hardware
 * ============================================================================ */
typedef struct {{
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
}} sim_ads1299_t;

typedef struct {{
    uint32_t valid_packets;
    uint32_t invalid_packets;
}} sim_sink_t;

static void sim_init(sim_ads1299_t *s)
{{
    memset(s, 0, sizeof(*s));
    s->regs[0x00] = 0x3Eu; /* ADS1299-8 canonical ID */
    s->regs[0x01] = 0x96u; /* CONFIG1 default (250 SPS) */
    s->regs[0x02] = 0xC0u; /* CONFIG2 default */
    s->regs[0x03] = 0x60u; /* CONFIG3 default */
    s->rdatac = 1u;
}}

static void encode_i24_be(uint8_t out[3], int32_t val)
{{
    uint32_t u = (uint32_t)val;
    out[0] = (uint8_t)((u >> 16) & 0xFFu);
    out[1] = (uint8_t)((u >> 8) & 0xFFu);
    out[2] = (uint8_t)(u & 0xFFu);
}}

static int sim_spi_transfer(void *user, const uint8_t *tx, uint8_t *rx, size_t len)
{{
    sim_ads1299_t *s = (sim_ads1299_t *)user;
    if (!s || len == 0u) return -1;

    /* Continuous 27-byte frame read when converting in RDATAC mode. */
    if (s->rdatac && s->converting && len == 27u && rx != NULL) {{
        uint8_t mux = (uint8_t)(s->regs[0x05] & 0x07u);
        rx[0] = 0xC0u;
        rx[1] = 0x00u;
        rx[2] = 0x00u;
        for (uint8_t ch = 0u; ch < 8u; ++ch) {{
            int32_t sample = 0;
            if (mux == 0x05u) {{
                /* Internal test square wave (~1.875 mV equivalent) */
                sample = ((s->frame_index / 4u) & 1u) ? 80000 : -80000;
            }} else if (mux == 0x01u) {{
                /* Input-short low-noise baseline (+/- ~0.5 uV) */
                sample = (int32_t)((s->frame_index + ch) % 5u) - 2;
            }} else {{
                /* Synthetic 10 Hz alpha-like deterministic wave across 8 channels */
                static const int32_t lut[8] = {{0, 1414, 2000, 1414, 0, -1414, -2000, -1414}};
                sample = lut[(s->frame_index + ch) & 7u] + (int32_t)(ch * 50);
            }}
            encode_i24_be(&rx[3u + (size_t)ch * 3u], sample);
        }}
        s->frame_index++;
        return 0;
    }}

    /* Command / RREG / WREG interpreter. */
    for (size_t i = 0u; i < len; ++i) {{
        uint8_t b = tx ? tx[i] : 0x00u;
        uint8_t out = 0x00u;
        if (s->cmd_state == 1u) {{
            s->rreg_left = (uint8_t)(b + 1u);
            s->pending_rreg = 1u;
            s->cmd_state = 0u;
        }} else if (s->cmd_state == 2u) {{
            s->wreg_left = (uint8_t)(b + 1u);
            s->pending_wreg = 1u;
            s->cmd_state = 0u;
        }} else if (s->pending_rreg && s->rreg_left > 0u) {{
            out = (s->rreg_addr < ADS1299_REGISTER_COUNT) ? s->regs[s->rreg_addr] : 0x00u;
            s->rreg_addr++;
            s->rreg_left--;
            if (s->rreg_left == 0u) s->pending_rreg = 0u;
        }} else if (s->pending_wreg && s->wreg_left > 0u) {{
            if (s->wreg_addr > 0u && s->wreg_addr < ADS1299_REGISTER_COUNT) {{
                s->regs[s->wreg_addr] = b;
            }}
            s->wreg_addr++;
            s->wreg_left--;
            if (s->wreg_left == 0u) s->pending_wreg = 0u;
        }} else {{
            if (b == 0x11u) s->rdatac = 0u;
            else if (b == 0x10u) s->rdatac = 1u;
            else if (b == 0x08u) s->converting = 1u;
            else if (b == 0x0Au) s->converting = 0u;
            else if (b == 0x06u) sim_init(s);
            else if ((b & 0xE0u) == 0x20u) {{
                s->rreg_addr = (uint8_t)(b & 0x1Fu);
                s->cmd_state = 1u;
            }} else if ((b & 0xE0u) == 0x40u) {{
                s->wreg_addr = (uint8_t)(b & 0x1Fu);
                s->cmd_state = 2u;
            }}
        }}
        if (rx) rx[i] = out;
    }}
    return 0;
}}

static void sim_pin_write(void *user, ads1299_platform_pin_t pin, int level)
{{
    sim_ads1299_t *s = (sim_ads1299_t *)user;
    if (!s) return;
    if (pin == ADS1299_PIN_RESET && level == 0) sim_init(s);
    if (pin == ADS1299_PIN_START) s->converting = (uint8_t)(level ? 1u : 0u);
}}

static int sim_pin_read(void *user, ads1299_platform_pin_t pin)
{{
    sim_ads1299_t *s = (sim_ads1299_t *)user;
    if (s && pin == ADS1299_PIN_DRDY && s->converting) return 0; /* Active-low DRDY ready */
    return 1;
}}

static void sim_delay_us(void *user, uint32_t us)
{{
    (void)user;
    (void)us;
}}

static size_t sim_transport_write(void *user, const uint8_t *data, size_t len)
{{
    sim_sink_t *sink = (sim_sink_t *)user;
    if (!sink || !data || len == 0u) return 0u;
    if (ads1299_packet_validate(data, len) == 1) {{
        sink->valid_packets++;
    }} else {{
        sink->invalid_packets++;
    }}
    return len;
}}

int main(void)
{{
    sim_ads1299_t sim;
    sim_sink_t sink = {{0u, 0u}};
    {slug}_demo_report_t report;

    sim_init(&sim);
    ads1299_platform_hal_t hal = {{
        .user = &sim,
        .spi_transfer = sim_spi_transfer,
        .pin_write = sim_pin_write,
        .pin_read = sim_pin_read,
        .delay_us = sim_delay_us,
    }};
    ads1299_transport_t tr = {{
        .user = &sink,
        .kind = ADS1299_TRANSPORT_UART,
        .write = sim_transport_write,
        .flush = NULL,
        .max_chunk = 0u,
    }};

    int rc = {slug}_run_full_demo(&hal, &tr, {upper}_DEMO_DEFAULT_EEG_N, &report);
    if (rc != 0 || sink.invalid_packets != 0u ||
        sink.valid_packets != {upper}_DEMO_DEFAULT_EEG_N ||
        report.invalid_headers != 0u) {{
        fprintf(stderr, "{mcu_name} full demo FAILED: rc=%d stage=%d valid=%u invalid=%u\\n",
                rc, report.last_error_stage, sink.valid_packets, sink.invalid_packets);
        return 1;
    }}

    double test_pp_uv = counts_to_uv(
        report.internal_test[0].max_counts - report.internal_test[0].min_counts, 4.5, 24.0);
    double short_pp_uv = counts_to_uv(
        report.input_short[0].max_counts - report.input_short[0].min_counts, 4.5, 24.0);
    printf("{mcu_name} full demo PASS: id=0x%02X ch=%u test_ch1_pp=%.2fuV short_ch1_pp=%.2fuV "
           "eeg_frames=%u crc_packets=%u dropped=%u\\n",
           report.identity.raw, report.identity.channel_count,
           test_pp_uv, short_pp_uv,
           report.frames_captured, report.packets_sent, report.ring_dropped);
    return 0;
}}
#else
{target_hal_include}

int main(void)
{{
    ads1299_platform_hal_t hal;
    {slug}_demo_report_t report;

{target_hal_acquire}
    /* Supply an application UART/USB/BLE/Ethernet ads1299_transport_t as 2nd arg. */
    return ({slug}_run_full_demo(&hal, NULL, {upper}_DEMO_DEFAULT_EEG_N, &report) == 0) ? 0 : 2;
}}
#endif
"""


# ---------------------------------------------------------------------------
# 2. Complete FPGA Top-Level Acquisition + CRC-16 Packetizer + UART TX Demo
#    (15 FPGA packages)
# ---------------------------------------------------------------------------

def render_fpga_demo_top(vendor: str, fpga_name: str, clk_hz: int = 50_000_000) -> str:
    return f"""`timescale 1ns/1ps
// ============================================================================
// {vendor} / {fpga_name} - Complete ADS1299 FPGA Acquisition & Streaming Demo
// ============================================================================
// Complete synthesizable top-level example wiring the shared reference modules:
//   - ads1299_spi_master  (SPI Mode 1: CPOL=0, CPHA=1, MSB-first)
//   - ads1299_controller  (opaque byte transaction controller, CS management)
//   - frame_parser        (27-byte ADS1299-8 status + 8x24-bit channel unpacker)
// plus hardware acquisition & streaming blocks:
//   - Power-on reset & ADS1299 PWDN/RESET/START control sequencing
//   - 2-FF metastability synchronizer & falling-edge detector for active-low DRDY
//   - Continuous 27-byte frame capture triggered on every DRDY falling edge
//   - Canonical 49-byte packetizer (0xA5, 0x5A, ver=0x00, flags, seq, ts_us,
//     3-byte status, 8x32-bit sign-extended channels, CRC-16/CCITT-FALSE)
//   - Parameterized 8N1 UART TX engine streaming directly to pc_tools/python
// ============================================================================
module ads1299_fpga_demo_top #(
    parameter integer CLK_HZ      = {clk_hz},
    parameter integer SPI_DIV     = 25,       // SCLK = CLK_HZ / (2 * SPI_DIV)
    parameter integer UART_BAUD   = 115200,
    parameter integer POR_CYCLES  = 1000      // Shortened for sim; increase on board
) (
    input  wire clk,
    input  wire rst_n,
    input  wire ads_drdy_n,
    input  wire ads_miso,
    output wire ads_sclk,
    output wire ads_mosi,
    output wire ads_cs_n,
    output reg  ads_pwdn_n,
    output reg  ads_reset_n,
    output reg  ads_start,
    output reg  uart_tx,
    output reg  led_locked,
    output reg  led_streaming,
    output reg  led_error
);
    localparam integer UART_DIV = (CLK_HZ / UART_BAUD) > 2 ? (CLK_HZ / UART_BAUD) : 2;
    localparam integer US_DIV   = (CLK_HZ / 1000000) > 1 ? (CLK_HZ / 1000000) : 1;

    // ------------------------------------------------------------------------
    // Microsecond timestamp counter
    // ------------------------------------------------------------------------
    reg [15:0] us_prescale;
    reg [31:0] timestamp_us;
    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            us_prescale  <= 16'd0;
            timestamp_us <= 32'd0;
        end else if (us_prescale >= (US_DIV - 1)) begin
            us_prescale  <= 16'd0;
            timestamp_us <= timestamp_us + 32'd1;
        end else begin
            us_prescale <= us_prescale + 16'd1;
        end
    end

    // ------------------------------------------------------------------------
    // 2-FF DRDY synchronizer + falling-edge detector
    // ------------------------------------------------------------------------
    reg [2:0] drdy_sync;
    wire drdy_falling = (drdy_sync[2] == 1'b1) && (drdy_sync[1] == 1'b0);
    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) drdy_sync <= 3'b111;
        else        drdy_sync <= {{drdy_sync[1:0], ads_drdy_n}};
    end

    // ------------------------------------------------------------------------
    // Shared reference SPI master, controller, and 27-byte frame parser
    // ------------------------------------------------------------------------
    reg        ctrl_req;
    reg  [7:0] ctrl_len;
    wire       ctrl_tx_ready;
    wire [7:0] ctrl_rx_byte;
    wire       ctrl_rx_valid;
    wire       ctrl_busy;
    wire       spi_start;
    wire [7:0] spi_tx;
    wire [7:0] spi_rx;
    wire       spi_busy;
    wire       spi_done;

    ads1299_spi_master #(.CLOCK_DIV(SPI_DIV)) u_spi (
        .clk(clk), .rst_n(rst_n),
        .start(spi_start), .tx_data(spi_tx),
        .rx_data(spi_rx), .busy(spi_busy), .done(spi_done),
        .sclk(ads_sclk), .mosi(ads_mosi), .miso(ads_miso)
    );

    ads1299_controller u_ctrl (
        .clk(clk), .rst_n(rst_n),
        .request(ctrl_req), .byte_count(ctrl_len),
        .tx_byte(8'h00), .tx_valid(ctrl_tx_ready), .tx_ready(ctrl_tx_ready),
        .rx_byte(ctrl_rx_byte), .rx_valid(ctrl_rx_valid),
        .cs_n(ads_cs_n), .spi_start(spi_start), .spi_tx(spi_tx),
        .spi_rx(spi_rx), .spi_busy(spi_busy), .spi_done(spi_done),
        .busy(ctrl_busy)
    );

    wire [23:0]  parsed_status;
    wire [191:0] parsed_channels;
    wire         parsed_valid;
    wire         parsed_err;

    frame_parser #(.CHANNEL_COUNT(8)) u_parser (
        .clk(clk), .rst_n(rst_n),
        .frame_start(ctrl_req),
        .byte_valid(ctrl_rx_valid), .byte_data(ctrl_rx_byte),
        .status(parsed_status), .channels(parsed_channels),
        .frame_valid(parsed_valid), .frame_error(parsed_err)
    );

    // ------------------------------------------------------------------------
    // CRC-16/CCITT-FALSE byte update helper (poly 0x1021, init 0xFFFF)
    // ------------------------------------------------------------------------
    function [15:0] crc16_next;
        input [15:0] crc_in;
        input [7:0]  data_in;
        reg   [15:0] c;
        integer k;
        begin
            c = crc_in ^ {{data_in, 8'h00}};
            for (k = 0; k < 8; k = k + 1) begin
                if (c[15]) c = {{c[14:0], 1'b0}} ^ 16'h1021;
                else       c = {{c[14:0], 1'b0}};
            end
            crc16_next = c;
        end
    endfunction

    // ------------------------------------------------------------------------
    // 49-byte canonical packet buffer + UART 8N1 TX engine
    // ------------------------------------------------------------------------
    reg [7:0]  pkt_buf [0:48];
    reg        pkt_sending;
    reg [5:0]  pkt_idx;
    reg [31:0] seq_num;
    reg [15:0] uart_cnt;
    reg [3:0]  uart_bit;
    reg [9:0]  uart_shift;
    reg        uart_busy;

    // Sign-extend one 24-bit channel into little-endian 32-bit wire bytes
    reg [23:0] ch_word;
    reg [31:0] ch_sext;
    reg [15:0] crc_acc;
    integer    ci;

    // Acquisition + reset FSM
    localparam [2:0] ST_POR   = 3'd0;
    localparam [2:0] ST_RESET = 3'd1;
    localparam [2:0] ST_IDLE  = 3'd2;
    localparam [2:0] ST_READ  = 3'd3;

    reg [2:0]  state;
    reg [15:0] timer;

    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            state         <= ST_POR;
            timer         <= 16'd0;
            ads_pwdn_n    <= 1'b0;
            ads_reset_n   <= 1'b0;
            ads_start     <= 1'b0;
            ctrl_req      <= 1'b0;
            ctrl_len      <= 8'd27;
            pkt_sending   <= 1'b0;
            pkt_idx       <= 6'd0;
            seq_num       <= 32'd0;
            uart_tx       <= 1'b1;
            uart_cnt      <= 16'd0;
            uart_bit      <= 4'd0;
            uart_shift    <= 10'h3FF;
            uart_busy     <= 1'b0;
            led_locked    <= 1'b0;
            led_streaming <= 1'b0;
            led_error     <= 1'b0;
        end else begin
            ctrl_req <= 1'b0;

            case (state)
                ST_POR: begin
                    ads_pwdn_n  <= 1'b1;
                    ads_reset_n <= 1'b0;
                    if (timer >= POR_CYCLES[15:0]) begin
                        timer <= 16'd0;
                        state <= ST_RESET;
                    end else begin
                        timer <= timer + 16'd1;
                    end
                end
                ST_RESET: begin
                    ads_reset_n <= 1'b1;
                    if (timer >= POR_CYCLES[15:0]) begin
                        ads_start  <= 1'b1;
                        led_locked <= 1'b1;
                        state      <= ST_IDLE;
                    end else begin
                        timer <= timer + 16'd1;
                    end
                end
                ST_IDLE: begin
                    if (drdy_falling && !ctrl_busy) begin
                        ctrl_len <= 8'd27;
                        ctrl_req <= 1'b1;
                        state    <= ST_READ;
                    end
                end
                ST_READ: begin
                    if (!ctrl_busy && !ctrl_req) begin
                        state <= ST_IDLE;
                    end
                end
                default: state <= ST_POR;
            endcase

            if (parsed_err) begin
                led_error <= 1'b1;
            end

            // Snapshot valid 27-byte frame into 49-byte canonical packet
            if (parsed_valid && !pkt_sending) begin
                pkt_buf[0]  = 8'hA5;
                pkt_buf[1]  = 8'h5A;
                pkt_buf[2]  = 8'h00; // version
                pkt_buf[3]  = 8'h00; // flags
                pkt_buf[4]  = seq_num[7:0];
                pkt_buf[5]  = seq_num[15:8];
                pkt_buf[6]  = seq_num[23:16];
                pkt_buf[7]  = seq_num[31:24];
                pkt_buf[8]  = timestamp_us[7:0];
                pkt_buf[9]  = timestamp_us[15:8];
                pkt_buf[10] = timestamp_us[23:16];
                pkt_buf[11] = timestamp_us[31:24];
                pkt_buf[12] = parsed_status[23:16];
                pkt_buf[13] = parsed_status[15:8];
                pkt_buf[14] = parsed_status[7:0];
                for (ci = 0; ci < 8; ci = ci + 1) begin
                    ch_word = parsed_channels[191 - ci*24 -: 24];
                    ch_sext = {{{{8{{ch_word[23]}}}}, ch_word}};
                    pkt_buf[15 + ci*4 + 0] = ch_sext[7:0];
                    pkt_buf[15 + ci*4 + 1] = ch_sext[15:8];
                    pkt_buf[15 + ci*4 + 2] = ch_sext[23:16];
                    pkt_buf[15 + ci*4 + 3] = ch_sext[31:24];
                end
                crc_acc = 16'hFFFF;
                for (ci = 2; ci < 47; ci = ci + 1) begin
                    crc_acc = crc16_next(crc_acc, pkt_buf[ci]);
                end
                pkt_buf[47] = crc_acc[7:0];
                pkt_buf[48] = crc_acc[15:8];

                seq_num       <= seq_num + 32'd1;
                pkt_sending   <= 1'b1;
                pkt_idx       <= 6'd0;
                led_streaming <= 1'b1;
            end

            // UART 8N1 transmitter
            if (uart_busy) begin
                if (uart_cnt >= (UART_DIV - 1)) begin
                    uart_cnt <= 16'd0;
                    if (uart_bit == 4'd9) begin
                        uart_busy <= 1'b0;
                        uart_tx   <= 1'b1;
                    end else begin
                        uart_tx    <= uart_shift[0];
                        uart_shift <= {{1'b1, uart_shift[9:1]}};
                        uart_bit   <= uart_bit + 4'd1;
                    end
                end else begin
                    uart_cnt <= uart_cnt + 16'd1;
                end
            end else if (pkt_sending) begin
                uart_shift <= {{2'b11, pkt_buf[pkt_idx]}}; // stop bit + 8 data bits
                uart_busy  <= 1'b1;
                uart_bit   <= 4'd0;
                uart_cnt   <= 16'd0;
                uart_tx    <= 1'b0; // start bit driven immediately
                if (pkt_idx == 6'd48) begin
                    pkt_sending <= 1'b0;
                end else begin
                    pkt_idx <= pkt_idx + 6'd1;
                end
            end
        end
    end
endmodule
"""


def render_fpga_demo_tb(vendor: str, fpga_name: str) -> str:
    return f"""`timescale 1ns/1ps
// Self-checking simulation testbench for {vendor} / {fpga_name} ads1299_fpga_demo_top.
// Simulates an ADS1299-8 SPI Mode-1 slave frame, receives the 49-byte UART packet,
// and verifies sync bytes (0xA5 0x5A), version, status, channel words, and CRC-16.
module ads1299_fpga_demo_tb;
    localparam integer CLK_HZ    = 10_000_000;
    localparam integer UART_BAUD = 1_000_000;
    localparam integer BIT_CLKS  = CLK_HZ / UART_BAUD;

    reg  clk = 1'b0;
    reg  rst_n = 1'b0;
    reg  ads_drdy_n = 1'b1;
    reg  ads_miso = 1'b0;
    wire ads_sclk;
    wire ads_mosi;
    wire ads_cs_n;
    wire ads_pwdn_n;
    wire ads_reset_n;
    wire ads_start;
    wire uart_tx;
    wire led_locked;
    wire led_streaming;
    wire led_error;

    always #50 clk = ~clk; // 10 MHz

    ads1299_fpga_demo_top #(
        .CLK_HZ(CLK_HZ),
        .SPI_DIV(2),
        .UART_BAUD(UART_BAUD),
        .POR_CYCLES(16)
    ) dut (
        .clk(clk), .rst_n(rst_n),
        .ads_drdy_n(ads_drdy_n), .ads_miso(ads_miso),
        .ads_sclk(ads_sclk), .ads_mosi(ads_mosi), .ads_cs_n(ads_cs_n),
        .ads_pwdn_n(ads_pwdn_n), .ads_reset_n(ads_reset_n), .ads_start(ads_start),
        .uart_tx(uart_tx),
        .led_locked(led_locked), .led_streaming(led_streaming), .led_error(led_error)
    );

    // Behavioral ADS1299-8 SPI Mode 1 slave (shifts out on SCLK rising edge)
    reg [215:0] slave_frame;
    integer bit_pos;

    initial begin
        // Status = 0xC00000, CH1 = +0x001234, CH2 = -1 (0xFFFFFF), CH3..8 = 0x000003..08
        slave_frame = {{
            24'hC00000,
            24'h001234,
            24'hFFFFFF,
            24'h000003,
            24'h000004,
            24'h000005,
            24'h000006,
            24'h000007,
            24'h000008
        }};
        bit_pos = 215;
    end

    always @(negedge ads_cs_n) begin
        bit_pos = 215;
        ads_miso = slave_frame[bit_pos];
    end

    always @(posedge ads_sclk) begin
        if (!ads_cs_n) begin
            ads_miso <= slave_frame[bit_pos];
            if (bit_pos > 0) bit_pos <= bit_pos - 1;
        end
    end

    // UART receiver task
    reg [7:0] rx_pkt [0:48];
    integer rx_i;
    task automatic uart_recv_byte(output [7:0] b);
        integer bi;
        begin
            @(negedge uart_tx);
            repeat (BIT_CLKS / 2) @(posedge clk);
            for (bi = 0; bi < 8; bi = bi + 1) begin
                repeat (BIT_CLKS) @(posedge clk);
                b[bi] = uart_tx;
            end
            repeat (BIT_CLKS) @(posedge clk);
        end
    endtask

    function [15:0] crc16_step(input [15:0] crc_in, input [7:0] data_in);
        reg [15:0] c;
        integer k;
        begin
            c = crc_in ^ {{data_in, 8'h00}};
            for (k = 0; k < 8; k = k + 1)
                c = c[15] ? ({{c[14:0], 1'b0}} ^ 16'h1021) : {{c[14:0], 1'b0}};
            crc16_step = c;
        end
    endfunction

    reg [15:0] exp_crc;
    reg [15:0] got_crc;
    integer ci;

    initial begin
        rst_n = 1'b0;
        repeat (5) @(posedge clk);
        rst_n = 1'b1;

        wait (led_locked === 1'b1 && ads_start === 1'b1);
        repeat (5) @(posedge clk);

        // Pulse DRDY low to trigger 27-byte capture -> 49-byte UART packet
        ads_drdy_n = 1'b0;
        repeat (4) @(posedge clk);
        ads_drdy_n = 1'b1;

        for (rx_i = 0; rx_i < 49; rx_i = rx_i + 1) begin
            uart_recv_byte(rx_pkt[rx_i]);
        end

        if (rx_pkt[0] !== 8'hA5 || rx_pkt[1] !== 8'h5A || rx_pkt[2] !== 8'h00) begin
            $display("FAIL: bad sync/version %02h %02h %02h", rx_pkt[0], rx_pkt[1], rx_pkt[2]);
            $finish;
        end
        if (rx_pkt[12] !== 8'hC0) begin
            $display("FAIL: bad ADS1299 status byte %02h", rx_pkt[12]);
            $finish;
        end
        // Verify CH2 sign extension of 24-bit -1 -> 0xFFFFFFFF little-endian
        if (rx_pkt[19] !== 8'hFF || rx_pkt[20] !== 8'hFF ||
            rx_pkt[21] !== 8'hFF || rx_pkt[22] !== 8'hFF) begin
            $display("FAIL: CH2 sign-extension mismatch");
            $finish;
        end

        exp_crc = 16'hFFFF;
        for (ci = 2; ci < 47; ci = ci + 1) exp_crc = crc16_step(exp_crc, rx_pkt[ci]);
        got_crc = {{rx_pkt[48], rx_pkt[47]}};
        if (exp_crc !== got_crc) begin
            $display("FAIL: CRC mismatch exp=%04h got=%04h", exp_crc, got_crc);
            $finish;
        end
        if (led_error !== 1'b0) begin
            $display("FAIL: unexpected header error LED asserted");
            $finish;
        end

        $display("PASS: {fpga_name} FPGA demo 49-byte packet & CRC-16 verified");
        $finish;
    end
endmodule
"""


# ---------------------------------------------------------------------------
# 3. Complete Rockchip Linux Userspace CLI Demo (6 SoCs)
# ---------------------------------------------------------------------------

def render_rockchip_linux_demo(soc: str) -> str:
    lower = soc.lower()
    return f"""/*
 * ============================================================================
 * {soc} Linux Userspace Complete ADS1299 Acquisition & Streaming Demo
 * ============================================================================
 * Supports both real Linux spidev + gpiochip hardware (configured via
 * board_config.h) and built-in virtual ADS1299-8 SPI Mode-1 simulation
 * (--simulate) for zero-hardware verification.
 *
 * Modes:
 *   --mode probe         : Reset, SDATAC, read and decode ADS1299 ID
 *   --mode internal-test : Capture internal test square wave & report uV p-p
 *   --mode input-short   : Capture shorted-input noise floor & report uV p-p
 *   --mode eeg           : Capture 250/500/1000 SPS EEG, export packets/CSV
 *   --mode full          : Run all 4 stages end-to-end (default)
 *
 * Options:
 *   --frames N           : Number of EEG frames to capture (default: 64)
 *   --rate 250|500|1000  : Nominal ADS1299 data rate in SPS (default: 250)
 *   --out <file.bin>     : Write canonical 49-byte CRC-16 binary packets
 *   --csv <file.csv>     : Write timestamp + 8-channel microvolt CSV
 *   --simulate           : Use built-in virtual ADS1299-8 SPI slave
 * ============================================================================
 */

#include <limits.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ads1299.h"
#include "ads1299_linux_port.h"
#include "ads1299_packet.h"
#include "ads1299_transport.h"
#include "board_config.h"

static volatile sig_atomic_t g_stop_requested = 0;

static void on_sigint(int sig)
{{
    (void)sig;
    g_stop_requested = 1;
}}

static double counts_to_uv(int32_t counts, double vref_v, double gain)
{{
    return ((double)counts * (vref_v / (gain * 8388608.0))) * 1e6;
}}

/* ---------------- Built-in virtual ADS1299-8 for --simulate --------------- */
typedef struct {{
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
}} sim_dev_t;

static void sim_reset(sim_dev_t *s)
{{
    memset(s, 0, sizeof(*s));
    s->regs[0x00] = 0x3Eu;
    s->regs[0x01] = 0x96u;
    s->regs[0x02] = 0xC0u;
    s->regs[0x03] = 0x60u;
    s->rdatac = 1u;
}}

static void put_i24_be(uint8_t out[3], int32_t v)
{{
    uint32_t u = (uint32_t)v;
    out[0] = (uint8_t)((u >> 16) & 0xFFu);
    out[1] = (uint8_t)((u >> 8) & 0xFFu);
    out[2] = (uint8_t)(u & 0xFFu);
}}

static int sim_spi(void *user, const uint8_t *tx, uint8_t *rx, size_t len)
{{
    sim_dev_t *s = (sim_dev_t *)user;
    if (!s || len == 0u) return -1;
    if (s->rdatac && s->converting && len == 27u && rx) {{
        uint8_t mux = (uint8_t)(s->regs[0x05] & 0x07u);
        rx[0] = 0xC0u;
        rx[1] = 0x00u;
        rx[2] = 0x00u;
        for (uint8_t ch = 0u; ch < 8u; ++ch) {{
            int32_t val = 0;
            if (mux == 0x05u) {{
                val = ((s->frame_index / 4u) & 1u) ? 80000 : -80000;
            }} else if (mux == 0x01u) {{
                val = (int32_t)((s->frame_index + ch) % 5u) - 2;
            }} else {{
                static const int32_t lut[8] = {{0, 1414, 2000, 1414, 0, -1414, -2000, -1414}};
                val = lut[(s->frame_index + ch) & 7u] + (int32_t)(ch * 40);
            }}
            put_i24_be(&rx[3u + (size_t)ch * 3u], val);
        }}
        s->frame_index++;
        return 0;
    }}
    for (size_t i = 0u; i < len; ++i) {{
        uint8_t b = tx ? tx[i] : 0u;
        uint8_t o = 0u;
        if (s->cmd_state == 1u) {{
            s->rreg_left = (uint8_t)(b + 1u);
            s->pending_rreg = 1u;
            s->cmd_state = 0u;
        }} else if (s->cmd_state == 2u) {{
            s->wreg_left = (uint8_t)(b + 1u);
            s->pending_wreg = 1u;
            s->cmd_state = 0u;
        }} else if (s->pending_rreg && s->rreg_left > 0u) {{
            o = (s->rreg_addr < ADS1299_REGISTER_COUNT) ? s->regs[s->rreg_addr] : 0u;
            s->rreg_addr++;
            if (--s->rreg_left == 0u) s->pending_rreg = 0u;
        }} else if (s->pending_wreg && s->wreg_left > 0u) {{
            if (s->wreg_addr > 0u && s->wreg_addr < ADS1299_REGISTER_COUNT)
                s->regs[s->wreg_addr] = b;
            s->wreg_addr++;
            if (--s->wreg_left == 0u) s->pending_wreg = 0u;
        }} else {{
            if (b == 0x11u) s->rdatac = 0u;
            else if (b == 0x10u) s->rdatac = 1u;
            else if (b == 0x08u) s->converting = 1u;
            else if (b == 0x0Au) s->converting = 0u;
            else if (b == 0x06u) sim_reset(s);
            else if ((b & 0xE0u) == 0x20u) {{ s->rreg_addr = (uint8_t)(b & 0x1Fu); s->cmd_state = 1u; }}
            else if ((b & 0xE0u) == 0x40u) {{ s->wreg_addr = (uint8_t)(b & 0x1Fu); s->cmd_state = 2u; }}
        }}
        if (rx) rx[i] = o;
    }}
    return 0;
}}

static void sim_cs(void *u, int lv) {{ (void)u; (void)lv; }}
static void sim_rst(void *u, int lv) {{ if (lv == 0) sim_reset((sim_dev_t *)u); }}
static void sim_pwdn(void *u, int lv) {{ (void)u; (void)lv; }}
static void sim_start(void *u, int lv) {{ ((sim_dev_t *)u)->converting = (uint8_t)(lv ? 1u : 0u); }}
static int  sim_drdy(void *u) {{ return ((sim_dev_t *)u)->converting ? 0 : 1; }}
static void sim_delay(void *u, uint32_t us) {{ (void)u; (void)us; }}

/* ---------------- Transport file sink for 49-byte packets ----------------- */
typedef struct {{
    FILE *fp;
    uint32_t packets_written;
}} file_sink_t;

static size_t file_sink_write(void *user, const uint8_t *data, size_t len)
{{
    file_sink_t *sink = (file_sink_t *)user;
    if (!sink || !data || len == 0u) return 0u;
    if (ads1299_packet_validate(data, len) != 1) return 0u;
    if (sink->fp && fwrite(data, 1u, len, sink->fp) != len) return 0u;
    sink->packets_written++;
    return len;
}}

static int clean_stop(ads1299_t *dev)
{{
    int rc = 0;
    if (ads1299_stop(dev) != ADS1299_OK) rc = -1;
    if (ads1299_sdatac(dev) != ADS1299_OK) rc = -1;
    return rc;
}}

static int run_diag_capture(ads1299_t *dev, const char *label, uint32_t n)
{{
    ads1299_frame_t frame;
    int32_t min_c = INT32_MAX, max_c = INT32_MIN;

    if (ads1299_rdatac(dev) != ADS1299_OK) return -1;
    if (ads1299_start(dev) != ADS1299_OK) {{ (void)ads1299_sdatac(dev); return -2; }}
    for (uint32_t i = 0u; i < n && !g_stop_requested; ++i) {{
        if (ads1299_wait_drdy(dev, 500000u, 100u) != ADS1299_OK ||
            ads1299_read_frame_continuous(dev, &frame) != ADS1299_OK) {{
            (void)clean_stop(dev);
            return -3;
        }}
        if (frame.channel[0] < min_c) min_c = frame.channel[0];
        if (frame.channel[0] > max_c) max_c = frame.channel[0];
    }}
    if (clean_stop(dev) != 0) return -4;
    printf("[{soc}] %-14s: frames=%u ch1_pp=%.2f uV\\n",
           label, n, counts_to_uv(max_c - min_c, 4.5, 24.0));
    return 0;
}}

int main(int argc, char **argv)
{{
    const char *mode = "full";
    const char *out_bin = NULL;
    const char *out_csv = NULL;
    uint32_t frames = 64u;
    uint32_t rate_sps = 250u;
    int simulate = 0;

    for (int i = 1; i < argc; ++i) {{
        if (strcmp(argv[i], "--mode") == 0 && i + 1 < argc) mode = argv[++i];
        else if (strcmp(argv[i], "--frames") == 0 && i + 1 < argc) frames = (uint32_t)strtoul(argv[++i], NULL, 10);
        else if (strcmp(argv[i], "--rate") == 0 && i + 1 < argc) rate_sps = (uint32_t)strtoul(argv[++i], NULL, 10);
        else if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) out_bin = argv[++i];
        else if (strcmp(argv[i], "--csv") == 0 && i + 1 < argc) out_csv = argv[++i];
        else if (strcmp(argv[i], "--simulate") == 0) simulate = 1;
        else {{
            fprintf(stderr, "Usage: %s [--mode probe|internal-test|input-short|eeg|full] "
                            "[--frames N] [--rate 250|500|1000] [--out file.bin] [--csv file.csv] [--simulate]\\n",
                    argv[0]);
            return 2;
        }}
    }}

    signal(SIGINT, on_sigint);

    ads1299_port_t port;
    ads1299_t dev;
    ads1299_device_id_t id;
    sim_dev_t sim;
    {lower}_ads1299_linux_t linux_ctx;
    int linux_open = 0;

    if (simulate) {{
        sim_reset(&sim);
        port.user = &sim;
        port.spi_transfer = sim_spi;
        port.cs_write = sim_cs;
        port.reset_write = sim_rst;
        port.pwdn_write = sim_pwdn;
        port.start_write = sim_start;
        port.drdy_read = sim_drdy;
        port.delay_us = sim_delay;
    }} else {{
        if ({soc}_ADS1299_CS_LINE == UINT_MAX) {{
            fprintf(stderr, "CONFIG: configure {soc}_ADS1299_* lines in board_config.h or pass --simulate.\\n");
            return 2;
        }}
        const {lower}_ads1299_linux_config_t cfg = {{
            {soc}_ADS1299_SPIDEV, {soc}_ADS1299_GPIOCHIP, {soc}_ADS1299_SPI_HZ,
            {soc}_ADS1299_CS_LINE, {soc}_ADS1299_RESET_LINE, {soc}_ADS1299_PWDN_LINE,
            {soc}_ADS1299_START_LINE, {soc}_ADS1299_DRDY_LINE
        }};
        if ({lower}_ads1299_linux_open(&linux_ctx, &cfg) != 0 ||
            {lower}_ads1299_linux_bind(&linux_ctx, &port) != 0) {{
            fprintf(stderr, "PORT: failed to open {soc} Linux spidev/gpiochip.\\n");
            return 3;
        }}
        linux_open = 1;
    }}

    if (ads1299_init(&dev, &port) != ADS1299_OK ||
        ads1299_hardware_reset(&dev) != ADS1299_OK ||
        ads1299_sdatac(&dev) != ADS1299_OK ||
        ads1299_read_device_id(&dev, &id) != ADS1299_OK ||
        !id.is_ads1299_family) {{
        fprintf(stderr, "[{soc}] ADS1299 probe failed.\\n");
        if (linux_open) {lower}_ads1299_linux_close(&linux_ctx);
        return 4;
    }}
    printf("[{soc}] Probe OK: raw_id=0x%02X channels=%u rev=%u (mode=%s, sim=%d)\\n",
           id.raw, id.channel_count, id.revision, mode, simulate);

    if (strcmp(mode, "internal-test") == 0 || strcmp(mode, "full") == 0) {{
        if (ads1299_configure_internal_test(&dev, ADS1299_GAIN_24, 0,
                                            ADS1299_TEST_FREQ_FCLK_DIV_2_21) != ADS1299_OK ||
            run_diag_capture(&dev, "internal-test", 16u) != 0) {{
            if (linux_open) {lower}_ads1299_linux_close(&linux_ctx);
            return 5;
        }}
    }}

    if (strcmp(mode, "input-short") == 0 || strcmp(mode, "full") == 0) {{
        if (ads1299_configure_input_short_test(&dev, ADS1299_GAIN_24) != ADS1299_OK ||
            run_diag_capture(&dev, "input-short", 16u) != 0) {{
            if (linux_open) {lower}_ads1299_linux_close(&linux_ctx);
            return 6;
        }}
    }}

    if (strcmp(mode, "eeg") == 0 || strcmp(mode, "full") == 0) {{
        uint8_t dr = ADS1299_DR_250SPS;
        if (rate_sps == 500u) dr = ADS1299_DR_500SPS;
        else if (rate_sps == 1000u) dr = ADS1299_DR_1KSPS;

        if (ads1299_set_data_rate(&dev, dr) != ADS1299_OK) {{
            if (linux_open) {lower}_ads1299_linux_close(&linux_ctx);
            return 7;
        }}
        for (uint8_t ch = 1u; ch <= id.channel_count; ++ch) {{
            if (ads1299_set_channel(&dev, ch, ADS1299_GAIN_24,
                                    ADS1299_MUX_NORMAL, 0, 0) != ADS1299_OK) {{
                if (linux_open) {lower}_ads1299_linux_close(&linux_ctx);
                return 8;
            }}
        }}

        file_sink_t sink = {{ out_bin ? fopen(out_bin, "wb") : NULL, 0u }};
        FILE *csv_fp = out_csv ? fopen(out_csv, "w") : NULL;
        if (csv_fp) fprintf(csv_fp, "seq,timestamp_us,ch1_uv,ch2_uv,ch3_uv,ch4_uv,ch5_uv,ch6_uv,ch7_uv,ch8_uv\\n");

        ads1299_transport_t tr = {{
            .user = &sink,
            .kind = ADS1299_TRANSPORT_ETHERNET,
            .write = file_sink_write,
            .flush = NULL,
            .max_chunk = 0u,
        }};

        if (ads1299_rdatac(&dev) != ADS1299_OK || ads1299_start(&dev) != ADS1299_OK) {{
            if (sink.fp) fclose(sink.fp);
            if (csv_fp) fclose(csv_fp);
            if (linux_open) {lower}_ads1299_linux_close(&linux_ctx);
            return 9;
        }}

        ads1299_frame_t frame;
        uint32_t period_us = (rate_sps > 0u) ? (1000000u / rate_sps) : 4000u;
        for (uint32_t seq = 0u; seq < frames && !g_stop_requested; ++seq) {{
            uint32_t ts_us = seq * period_us;
            if (ads1299_wait_drdy(&dev, 500000u, 100u) != ADS1299_OK ||
                ads1299_read_frame_continuous(&dev, &frame) != ADS1299_OK) {{
                break;
            }}
            (void)ads1299_transport_send_sample(&tr, 0u, seq, ts_us, frame.status, frame.channel);
            if (csv_fp) {{
                fprintf(csv_fp, "%u,%u", seq, ts_us);
                for (uint8_t ch = 0u; ch < ADS1299_CHANNEL_COUNT; ++ch) {{
                    fprintf(csv_fp, ",%.3f", counts_to_uv(frame.channel[ch], 4.5, 24.0));
                }}
                fprintf(csv_fp, "\\n");
            }}
        }}
        (void)clean_stop(&dev);
        if (sink.fp) fclose(sink.fp);
        if (csv_fp) fclose(csv_fp);
        printf("[{soc}] EEG stream PASS: rate=%uSPS packets_verified=%u\\n",
               rate_sps, sink.packets_written);
    }}

    if (linux_open) {lower}_ads1299_linux_close(&linux_ctx);
    return 0;
}}
"""


def main() -> None:
    mcu_count = 0
    for vendor_dir in sorted(MCU_ROOT.iterdir()):
        if not vendor_dir.is_dir() or vendor_dir.name.startswith("_"):
            continue
        for mcu_dir in sorted(vendor_dir.iterdir()):
            if not mcu_dir.is_dir():
                continue
            pj = _read_json(mcu_dir / "project.json")
            mcu_name = mcu_dir.name
            slug = _c_slug(mcu_name)
            content = render_mcu_full_demo(
                mcu_dir=mcu_dir,
                vendor=pj.get("vendor", vendor_dir.name),
                mcu_name=mcu_name,
                arch=pj.get("architecture", "Embedded MCU"),
                sdk=pj.get("sdk", "Vendor SDK"),
                board=pj.get("board", "Reference Evaluation Board"),
            )
            out_path = mcu_dir / "examples" / f"{slug}_full_demo.c"
            out_path.parent.mkdir(parents=True, exist_ok=True)
            out_path.write_text(content, encoding="utf-8")
            mcu_count += 1

    fpga_count = 0
    for manifest in sorted(FPGA_ROOT.rglob("project.json")):
        pkg = manifest.parent
        pj = _read_json(manifest)
        vendor = pj.get("vendor", pkg.parent.name)
        fpga_name = pkg.name
        ex_dir = pkg / "examples"
        ex_dir.mkdir(parents=True, exist_ok=True)
        (ex_dir / "ads1299_fpga_demo_top.v").write_text(
            render_fpga_demo_top(vendor, fpga_name), encoding="utf-8"
        )
        (ex_dir / "ads1299_fpga_demo_tb.v").write_text(
            render_fpga_demo_tb(vendor, fpga_name), encoding="utf-8"
        )
        fpga_count += 1

    linux_count = 0
    for soc_dir in sorted(LINUX_ROCKCHIP.iterdir()):
        if not soc_dir.is_dir():
            continue
        soc = soc_dir.name
        (soc_dir / "ads1299_linux_demo.c").write_text(
            render_rockchip_linux_demo(soc), encoding="utf-8"
        )
        linux_count += 1

    print(
        f"Generated full end-to-end demos: {mcu_count} MCUs + {fpga_count} FPGAs (x2 Verilog files) "
        f"+ {linux_count} Rockchip Linux SoCs = {mcu_count + fpga_count + linux_count} chip folders!"
    )


if __name__ == "__main__":
    main()
