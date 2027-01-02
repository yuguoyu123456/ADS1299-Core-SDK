#define _POSIX_C_SOURCE 200809L
#include "ads1299_linux_port.h"

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <linux/gpio.h>
#include <linux/spi/spidev.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>

/* Support modern Linux 5.10+/6.x GPIO v2 UAPI with automatic v1 fallback. */
static void fds_init(jetson_orin_ads1299_linux_t *c) {
    c->spi_fd = -1;
    c->cs_fd = -1;
    c->reset_fd = -1;
    c->pwdn_fd = -1;
    c->start_fd = -1;
    c->drdy_fd = -1;
}

static int req_line_out(int chip_fd, unsigned int offset, int default_val, const char *label) {
#ifdef GPIO_V2_GET_LINE_IOCTL
    struct gpio_v2_line_request req2;
    memset(&req2, 0, sizeof(req2));
    req2.offsets[0] = offset;
    req2.num_lines = 1u;
    req2.config.flags = GPIO_V2_LINE_FLAG_OUTPUT;
    req2.config.num_attrs = 1u;
    req2.config.attrs[0].attr.id = GPIO_V2_LINE_ATTR_ID_OUTPUT_VALUES;
    req2.config.attrs[0].attr.values = default_val ? 1ULL : 0ULL;
    req2.config.attrs[0].mask = 1ULL;
    strncpy(req2.consumer, label, sizeof(req2.consumer) - 1u);
    if (ioctl(chip_fd, GPIO_V2_GET_LINE_IOCTL, &req2) == 0 && req2.fd >= 0) {
        return req2.fd;
    }
#endif
    struct gpiohandle_request req1;
    memset(&req1, 0, sizeof(req1));
    req1.lineoffsets[0] = offset;
    req1.flags = GPIOHANDLE_REQUEST_OUTPUT;
    req1.lines = 1u;
    req1.default_values[0] = default_val ? 1u : 0u;
    strncpy(req1.consumer_label, label, sizeof(req1.consumer_label) - 1u);
    return (ioctl(chip_fd, GPIO_GET_LINEHANDLE_IOCTL, &req1) < 0) ? -errno : req1.fd;
}

static int req_line_in(int chip_fd, unsigned int offset, const char *label) {
#ifdef GPIO_V2_GET_LINE_IOCTL
    struct gpio_v2_line_request req2;
    memset(&req2, 0, sizeof(req2));
    req2.offsets[0] = offset;
    req2.num_lines = 1u;
    req2.config.flags = GPIO_V2_LINE_FLAG_INPUT;
    strncpy(req2.consumer, label, sizeof(req2.consumer) - 1u);
    if (ioctl(chip_fd, GPIO_V2_GET_LINE_IOCTL, &req2) == 0 && req2.fd >= 0) {
        return req2.fd;
    }
#endif
    struct gpiohandle_request req1;
    memset(&req1, 0, sizeof(req1));
    req1.lineoffsets[0] = offset;
    req1.flags = GPIOHANDLE_REQUEST_INPUT;
    req1.lines = 1u;
    strncpy(req1.consumer_label, label, sizeof(req1.consumer_label) - 1u);
    return (ioctl(chip_fd, GPIO_GET_LINEHANDLE_IOCTL, &req1) < 0) ? -errno : req1.fd;
}

static int line_set(int fd, int value) {
    if (fd < 0) return -ENODEV;
#ifdef GPIO_V2_LINE_SET_VALUES_IOCTL
    struct gpio_v2_line_values v2;
    memset(&v2, 0, sizeof(v2));
    v2.mask = 1ULL;
    v2.bits = value ? 1ULL : 0ULL;
    if (ioctl(fd, GPIO_V2_LINE_SET_VALUES_IOCTL, &v2) == 0) {
        return 0;
    }
#endif
    struct gpiohandle_data d1;
    memset(&d1, 0, sizeof(d1));
    d1.values[0] = value ? 1u : 0u;
    return (ioctl(fd, GPIOHANDLE_SET_LINE_VALUES_IOCTL, &d1) < 0) ? -errno : 0;
}

static int line_get(int fd) {
    if (fd < 0) return -ENODEV;
#ifdef GPIO_V2_LINE_GET_VALUES_IOCTL
    struct gpio_v2_line_values v2;
    memset(&v2, 0, sizeof(v2));
    v2.mask = 1ULL;
    if (ioctl(fd, GPIO_V2_LINE_GET_VALUES_IOCTL, &v2) == 0) {
        return (v2.bits & 1ULL) ? 1 : 0;
    }
#endif
    struct gpiohandle_data d1;
    memset(&d1, 0, sizeof(d1));
    if (ioctl(fd, GPIOHANDLE_GET_LINE_VALUES_IOCTL, &d1) < 0) return -errno;
    return d1.values[0] ? 1 : 0;
}

static int spi_cb(void *u, const uint8_t *tx, uint8_t *rx, size_t n) {
    jetson_orin_ads1299_linux_t *c = (jetson_orin_ads1299_linux_t *)u;
    struct spi_ioc_transfer t;
    if (!c || c->spi_fd < 0 || n == 0u) return -EINVAL;
    memset(&t, 0, sizeof(t));
    t.tx_buf = (uintptr_t)tx;
    t.rx_buf = (uintptr_t)rx;
    t.len = (uint32_t)n;
    t.speed_hz = c->spi_hz;
    t.bits_per_word = 8u;
    return (ioctl(c->spi_fd, SPI_IOC_MESSAGE(1), &t) < 0) ? -errno : 0;
}

static void cs_cb(void *u, int v)    { jetson_orin_ads1299_linux_t *c = u; if (c) (void)line_set(c->cs_fd, v); }
static void rst_cb(void *u, int v)   { jetson_orin_ads1299_linux_t *c = u; if (c && c->reset_fd >= 0) (void)line_set(c->reset_fd, v); }
static void pwdn_cb(void *u, int v)  { jetson_orin_ads1299_linux_t *c = u; if (c && c->pwdn_fd >= 0) (void)line_set(c->pwdn_fd, v); }
static void start_cb(void *u, int v) { jetson_orin_ads1299_linux_t *c = u; if (c && c->start_fd >= 0) (void)line_set(c->start_fd, v); }
static int  drdy_cb(void *u)         { jetson_orin_ads1299_linux_t *c = u; return c ? line_get(c->drdy_fd) : -EINVAL; }

static void delay_cb(void *u, uint32_t us) {
    (void)u;
    struct timespec req = { (time_t)(us / 1000000u), (long)((us % 1000000u) * 1000u) };
    while (nanosleep(&req, &req) < 0 && errno == EINTR) {}
}

int jetson_orin_ads1299_linux_open(jetson_orin_ads1299_linux_t *c,
                               const jetson_orin_ads1299_linux_config_t *cfg) {
    if (!c || !cfg || !cfg->spidev_path || !cfg->gpiochip_path ||
        cfg->spi_hz == 0u || cfg->cs_line == UINT_MAX) {
        return -EINVAL;
    }
    fds_init(c);
    c->spi_hz = cfg->spi_hz;
    c->spi_fd = open(cfg->spidev_path, O_RDWR | O_CLOEXEC);
    if (c->spi_fd < 0) return -errno;

    /* Prefer SPI_MODE_1 | SPI_NO_CS; fall back to SPI_MODE_1 if controller driver rejects SPI_NO_CS. */
    uint8_t mode_no_cs = (uint8_t)(SPI_MODE_1 | SPI_NO_CS);
    uint8_t mode_plain = (uint8_t)SPI_MODE_1;
    uint8_t bits = 8u;
    uint32_t speed = cfg->spi_hz;
    if (ioctl(c->spi_fd, SPI_IOC_WR_MODE, &mode_no_cs) < 0 &&
        ioctl(c->spi_fd, SPI_IOC_WR_MODE, &mode_plain) < 0) {
        int e = errno;
        jetson_orin_ads1299_linux_close(c);
        return -e;
    }
    if (ioctl(c->spi_fd, SPI_IOC_WR_BITS_PER_WORD, &bits) < 0 ||
        ioctl(c->spi_fd, SPI_IOC_WR_MAX_SPEED_HZ, &speed) < 0) {
        int e = errno;
        jetson_orin_ads1299_linux_close(c);
        return -e;
    }

    int chip = open(cfg->gpiochip_path, O_RDONLY | O_CLOEXEC);
    if (chip < 0) {
        int e = errno;
        jetson_orin_ads1299_linux_close(c);
        return -e;
    }

    c->cs_fd = req_line_out(chip, cfg->cs_line, 1, "ads1299-cs");
    c->reset_fd = (cfg->reset_line == UINT_MAX) ? -1 : req_line_out(chip, cfg->reset_line, 1, "ads1299-reset");
    c->pwdn_fd  = (cfg->pwdn_line == UINT_MAX)  ? -1 : req_line_out(chip, cfg->pwdn_line, 1, "ads1299-pwdn");
    c->start_fd = (cfg->start_line == UINT_MAX) ? -1 : req_line_out(chip, cfg->start_line, 0, "ads1299-start");
    c->drdy_fd  = (cfg->drdy_line == UINT_MAX)  ? -1 : req_line_in(chip, cfg->drdy_line, "ads1299-drdy");
    close(chip);

    if (c->cs_fd < 0 ||
        (cfg->reset_line != UINT_MAX && c->reset_fd < 0) ||
        (cfg->pwdn_line != UINT_MAX && c->pwdn_fd < 0) ||
        (cfg->start_line != UINT_MAX && c->start_fd < 0) ||
        (cfg->drdy_line != UINT_MAX && c->drdy_fd < 0)) {
        jetson_orin_ads1299_linux_close(c);
        return -EIO;
    }
    return 0;
}

void jetson_orin_ads1299_linux_close(jetson_orin_ads1299_linux_t *c) {
    if (!c) return;
    if (c->drdy_fd >= 0) close(c->drdy_fd);
    if (c->start_fd >= 0) close(c->start_fd);
    if (c->pwdn_fd >= 0) close(c->pwdn_fd);
    if (c->reset_fd >= 0) close(c->reset_fd);
    if (c->cs_fd >= 0) close(c->cs_fd);
    if (c->spi_fd >= 0) close(c->spi_fd);
    fds_init(c);
    c->spi_hz = 0u;
}

int jetson_orin_ads1299_linux_bind(jetson_orin_ads1299_linux_t *c, ads1299_port_t *p) {
    if (!c || !p || c->spi_fd < 0 || c->cs_fd < 0) return -EINVAL;
    memset(p, 0, sizeof(*p));
    p->user = c;
    p->spi_transfer = spi_cb;
    p->cs_write = cs_cb;
    p->reset_write = (c->reset_fd >= 0) ? rst_cb : NULL;
    p->pwdn_write  = (c->pwdn_fd >= 0)  ? pwdn_cb : NULL;
    p->start_write = (c->start_fd >= 0) ? start_cb : NULL;
    p->drdy_read   = (c->drdy_fd >= 0)  ? drdy_cb : NULL;
    p->delay_us    = delay_cb;
    return 0;
}
