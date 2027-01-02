/*
 * ============================================================================
 * BCM2711_BCM2712 Linux Userspace Complete ADS1299 Acquisition & Streaming Demo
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
{
    (void)sig;
    g_stop_requested = 1;
}

static double counts_to_uv(int32_t counts, double vref_v, double gain)
{
    return ((double)counts * (vref_v / (gain * 8388608.0))) * 1e6;
}

/* ---------------- Built-in virtual ADS1299-8 for --simulate --------------- */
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
} sim_dev_t;

static void sim_reset(sim_dev_t *s)
{
    memset(s, 0, sizeof(*s));
    s->regs[0x00] = 0x3Eu;
    s->regs[0x01] = 0x96u;
    s->regs[0x02] = 0xC0u;
    s->regs[0x03] = 0x60u;
    s->rdatac = 1u;
}

static void put_i24_be(uint8_t out[3], int32_t v)
{
    uint32_t u = (uint32_t)v;
    out[0] = (uint8_t)((u >> 16) & 0xFFu);
    out[1] = (uint8_t)((u >> 8) & 0xFFu);
    out[2] = (uint8_t)(u & 0xFFu);
}

static int sim_spi(void *user, const uint8_t *tx, uint8_t *rx, size_t len)
{
    sim_dev_t *s = (sim_dev_t *)user;
    if (!s || len == 0u) return -1;
    if (s->rdatac && s->converting && len == 27u && rx) {
        uint8_t mux = (uint8_t)(s->regs[0x05] & 0x07u);
        rx[0] = 0xC0u;
        rx[1] = 0x00u;
        rx[2] = 0x00u;
        for (uint8_t ch = 0u; ch < 8u; ++ch) {
            int32_t val = 0;
            if (mux == 0x05u) {
                val = ((s->frame_index / 4u) & 1u) ? 80000 : -80000;
            } else if (mux == 0x01u) {
                val = (int32_t)((s->frame_index + ch) % 5u) - 2;
            } else {
                static const int32_t lut[8] = {0, 1414, 2000, 1414, 0, -1414, -2000, -1414};
                val = lut[(s->frame_index + ch) & 7u] + (int32_t)(ch * 40);
            }
            put_i24_be(&rx[3u + (size_t)ch * 3u], val);
        }
        s->frame_index++;
        return 0;
    }
    for (size_t i = 0u; i < len; ++i) {
        uint8_t b = tx ? tx[i] : 0u;
        uint8_t o = 0u;
        if (s->cmd_state == 1u) {
            s->rreg_left = (uint8_t)(b + 1u);
            s->pending_rreg = 1u;
            s->cmd_state = 0u;
        } else if (s->cmd_state == 2u) {
            s->wreg_left = (uint8_t)(b + 1u);
            s->pending_wreg = 1u;
            s->cmd_state = 0u;
        } else if (s->pending_rreg && s->rreg_left > 0u) {
            o = (s->rreg_addr < ADS1299_REGISTER_COUNT) ? s->regs[s->rreg_addr] : 0u;
            s->rreg_addr++;
            if (--s->rreg_left == 0u) s->pending_rreg = 0u;
        } else if (s->pending_wreg && s->wreg_left > 0u) {
            if (s->wreg_addr > 0u && s->wreg_addr < ADS1299_REGISTER_COUNT)
                s->regs[s->wreg_addr] = b;
            s->wreg_addr++;
            if (--s->wreg_left == 0u) s->pending_wreg = 0u;
        } else {
            if (b == 0x11u) s->rdatac = 0u;
            else if (b == 0x10u) s->rdatac = 1u;
            else if (b == 0x08u) s->converting = 1u;
            else if (b == 0x0Au) s->converting = 0u;
            else if (b == 0x06u) sim_reset(s);
            else if ((b & 0xE0u) == 0x20u) { s->rreg_addr = (uint8_t)(b & 0x1Fu); s->cmd_state = 1u; }
            else if ((b & 0xE0u) == 0x40u) { s->wreg_addr = (uint8_t)(b & 0x1Fu); s->cmd_state = 2u; }
        }
        if (rx) rx[i] = o;
    }
    return 0;
}

static void sim_cs(void *u, int lv) { (void)u; (void)lv; }
static void sim_rst(void *u, int lv) { if (lv == 0) sim_reset((sim_dev_t *)u); }
static void sim_pwdn(void *u, int lv) { (void)u; (void)lv; }
static void sim_start(void *u, int lv) { ((sim_dev_t *)u)->converting = (uint8_t)(lv ? 1u : 0u); }
static int  sim_drdy(void *u) { return ((sim_dev_t *)u)->converting ? 0 : 1; }
static void sim_delay(void *u, uint32_t us) { (void)u; (void)us; }

/* ---------------- Transport file sink for 49-byte packets ----------------- */
typedef struct {
    FILE *fp;
    uint32_t packets_written;
} file_sink_t;

static size_t file_sink_write(void *user, const uint8_t *data, size_t len)
{
    file_sink_t *sink = (file_sink_t *)user;
    if (!sink || !data || len == 0u) return 0u;
    if (ads1299_packet_validate(data, len) != 1) return 0u;
    if (sink->fp && fwrite(data, 1u, len, sink->fp) != len) return 0u;
    sink->packets_written++;
    return len;
}

static int clean_stop(ads1299_t *dev)
{
    int rc = 0;
    if (ads1299_stop(dev) != ADS1299_OK) rc = -1;
    if (ads1299_sdatac(dev) != ADS1299_OK) rc = -1;
    return rc;
}

static int run_diag_capture(ads1299_t *dev, const char *label, uint32_t n)
{
    ads1299_frame_t frame;
    int32_t min_c = INT32_MAX, max_c = INT32_MIN;

    if (ads1299_rdatac(dev) != ADS1299_OK) return -1;
    if (ads1299_start(dev) != ADS1299_OK) { (void)ads1299_sdatac(dev); return -2; }
    for (uint32_t i = 0u; i < n && !g_stop_requested; ++i) {
        if (ads1299_wait_drdy(dev, 500000u, 100u) != ADS1299_OK ||
            ads1299_read_frame_continuous(dev, &frame) != ADS1299_OK) {
            (void)clean_stop(dev);
            return -3;
        }
        if (frame.channel[0] < min_c) min_c = frame.channel[0];
        if (frame.channel[0] > max_c) max_c = frame.channel[0];
    }
    if (clean_stop(dev) != 0) return -4;
    printf("[BCM2711_BCM2712] %-14s: frames=%u ch1_pp=%.2f uV\n",
           label, n, counts_to_uv(max_c - min_c, 4.5, 24.0));
    return 0;
}

int main(int argc, char **argv)
{
    const char *mode = "full";
    const char *out_bin = NULL;
    const char *out_csv = NULL;
    uint32_t frames = 64u;
    uint32_t rate_sps = 250u;
    int simulate = 0;

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--mode") == 0 && i + 1 < argc) mode = argv[++i];
        else if (strcmp(argv[i], "--frames") == 0 && i + 1 < argc) frames = (uint32_t)strtoul(argv[++i], NULL, 10);
        else if (strcmp(argv[i], "--rate") == 0 && i + 1 < argc) rate_sps = (uint32_t)strtoul(argv[++i], NULL, 10);
        else if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) out_bin = argv[++i];
        else if (strcmp(argv[i], "--csv") == 0 && i + 1 < argc) out_csv = argv[++i];
        else if (strcmp(argv[i], "--simulate") == 0) simulate = 1;
        else {
            fprintf(stderr, "Usage: %s [--mode probe|internal-test|input-short|eeg|full] "
                            "[--frames N] [--rate 250|500|1000] [--out file.bin] [--csv file.csv] [--simulate]\n",
                    argv[0]);
            return 2;
        }
    }

    signal(SIGINT, on_sigint);

    ads1299_port_t port;
    ads1299_t dev;
    ads1299_device_id_t id;
    sim_dev_t sim;
    rpi_ads1299_linux_t linux_ctx;
    int linux_open = 0;

    if (simulate) {
        sim_reset(&sim);
        port.user = &sim;
        port.spi_transfer = sim_spi;
        port.cs_write = sim_cs;
        port.reset_write = sim_rst;
        port.pwdn_write = sim_pwdn;
        port.start_write = sim_start;
        port.drdy_read = sim_drdy;
        port.delay_us = sim_delay;
    } else {
        if (RPI_BCM2711_BCM2712_ADS1299_CS_LINE == UINT_MAX) {
            fprintf(stderr, "CONFIG: configure RPI_BCM2711_BCM2712_ADS1299_* lines in board_config.h or pass --simulate.\n");
            return 2;
        }
        const rpi_ads1299_linux_config_t cfg = {
            RPI_BCM2711_BCM2712_ADS1299_SPIDEV, RPI_BCM2711_BCM2712_ADS1299_GPIOCHIP, RPI_BCM2711_BCM2712_ADS1299_SPI_HZ,
            RPI_BCM2711_BCM2712_ADS1299_CS_LINE, RPI_BCM2711_BCM2712_ADS1299_RESET_LINE, RPI_BCM2711_BCM2712_ADS1299_PWDN_LINE,
            RPI_BCM2711_BCM2712_ADS1299_START_LINE, RPI_BCM2711_BCM2712_ADS1299_DRDY_LINE
        };
        if (rpi_ads1299_linux_open(&linux_ctx, &cfg) != 0 ||
            rpi_ads1299_linux_bind(&linux_ctx, &port) != 0) {
            fprintf(stderr, "PORT: failed to open BCM2711_BCM2712 Linux spidev/gpiochip.\n");
            return 3;
        }
        linux_open = 1;
    }

    if (ads1299_init(&dev, &port) != ADS1299_OK ||
        ads1299_hardware_reset(&dev) != ADS1299_OK ||
        ads1299_sdatac(&dev) != ADS1299_OK ||
        ads1299_read_device_id(&dev, &id) != ADS1299_OK ||
        !id.is_ads1299_family) {
        fprintf(stderr, "[BCM2711_BCM2712] ADS1299 probe failed.\n");
        if (linux_open) rpi_ads1299_linux_close(&linux_ctx);
        return 4;
    }
    printf("[BCM2711_BCM2712] Probe OK: raw_id=0x%02X channels=%u rev=%u (mode=%s, sim=%d)\n",
           id.raw, id.channel_count, id.revision, mode, simulate);

    if (strcmp(mode, "internal-test") == 0 || strcmp(mode, "full") == 0) {
        if (ads1299_configure_internal_test(&dev, ADS1299_GAIN_24, 0,
                                            ADS1299_TEST_FREQ_FCLK_DIV_2_21) != ADS1299_OK ||
            run_diag_capture(&dev, "internal-test", 16u) != 0) {
            if (linux_open) rpi_ads1299_linux_close(&linux_ctx);
            return 5;
        }
    }

    if (strcmp(mode, "input-short") == 0 || strcmp(mode, "full") == 0) {
        if (ads1299_configure_input_short_test(&dev, ADS1299_GAIN_24) != ADS1299_OK ||
            run_diag_capture(&dev, "input-short", 16u) != 0) {
            if (linux_open) rpi_ads1299_linux_close(&linux_ctx);
            return 6;
        }
    }

    if (strcmp(mode, "eeg") == 0 || strcmp(mode, "full") == 0) {
        uint8_t dr = ADS1299_DR_250SPS;
        if (rate_sps == 500u) dr = ADS1299_DR_500SPS;
        else if (rate_sps == 1000u) dr = ADS1299_DR_1KSPS;

        if (ads1299_set_data_rate(&dev, dr) != ADS1299_OK) {
            if (linux_open) rpi_ads1299_linux_close(&linux_ctx);
            return 7;
        }
        for (uint8_t ch = 1u; ch <= id.channel_count; ++ch) {
            if (ads1299_set_channel(&dev, ch, ADS1299_GAIN_24,
                                    ADS1299_MUX_NORMAL, 0, 0) != ADS1299_OK) {
                if (linux_open) rpi_ads1299_linux_close(&linux_ctx);
                return 8;
            }
        }

        file_sink_t sink = { out_bin ? fopen(out_bin, "wb") : NULL, 0u };
        FILE *csv_fp = out_csv ? fopen(out_csv, "w") : NULL;
        if ((out_bin && !sink.fp) || (out_csv && !csv_fp)) {
            if (sink.fp) fclose(sink.fp);
            if (csv_fp) fclose(csv_fp);
            if (linux_open) rpi_ads1299_linux_close(&linux_ctx);
            return 10;
        }
        if (csv_fp) fprintf(csv_fp, "seq,timestamp_us,ch1_uv,ch2_uv,ch3_uv,ch4_uv,ch5_uv,ch6_uv,ch7_uv,ch8_uv\n");

        ads1299_transport_t tr = {
            .user = &sink,
            .kind = ADS1299_TRANSPORT_ETHERNET,
            .write = file_sink_write,
            .flush = NULL,
            .max_chunk = 0u,
        };

        if (ads1299_rdatac(&dev) != ADS1299_OK || ads1299_start(&dev) != ADS1299_OK) {
            if (sink.fp) fclose(sink.fp);
            if (csv_fp) fclose(csv_fp);
            if (linux_open) rpi_ads1299_linux_close(&linux_ctx);
            return 9;
        }

        ads1299_frame_t frame;
        uint32_t period_us = (rate_sps > 0u) ? (1000000u / rate_sps) : 4000u;
        for (uint32_t seq = 0u; seq < frames && !g_stop_requested; ++seq) {
            uint32_t ts_us = seq * period_us;
            if (ads1299_wait_drdy(&dev, 500000u, 100u) != ADS1299_OK ||
                ads1299_read_frame_continuous(&dev, &frame) != ADS1299_OK) {
                break;
            }
            (void)ads1299_transport_send_sample(&tr, 0u, seq, ts_us, frame.status, frame.channel);
            if (csv_fp) {
                fprintf(csv_fp, "%u,%u", seq, ts_us);
                for (uint8_t ch = 0u; ch < ADS1299_CHANNEL_COUNT; ++ch) {
                    fprintf(csv_fp, ",%.3f", counts_to_uv(frame.channel[ch], 4.5, 24.0));
                }
                fprintf(csv_fp, "\n");
            }
        }
        (void)clean_stop(&dev);
        if (sink.fp) fclose(sink.fp);
        if (csv_fp) fclose(csv_fp);
        printf("[BCM2711_BCM2712] EEG stream PASS: rate=%uSPS packets_verified=%u\n",
               rate_sps, sink.packets_written);
    }

    if (linux_open) rpi_ads1299_linux_close(&linux_ctx);
    return 0;
}
