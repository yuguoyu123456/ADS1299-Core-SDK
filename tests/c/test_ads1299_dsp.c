#include "ads1299.h"
#include "ads1299_dsp.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(cond) do { \
    if (!(cond)) { \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        exit(1); \
    } \
} while (0)

static void test_spsc_ring_buffer(void) {
    ads1299_sample_slot_t storage[4];
    ads1299_spsc_ring_t ring;
    CHECK(ads1299_spsc_ring_init(&ring, storage, 3u) == -1); /* non-power-of-two rejected */
    CHECK(ads1299_spsc_ring_init(&ring, storage, 4u) == 0);

    for (uint32_t i = 0u; i < 4u; ++i) {
        ads1299_sample_slot_t slot = {0};
        slot.sequence = 100u + i;
        slot.channels[0] = (int32_t)(i * 10u);
        CHECK(ads1299_spsc_ring_push(&ring, &slot) == 0);
    }
    CHECK(ads1299_spsc_ring_count(&ring) == 4u);

    ads1299_sample_slot_t overflow_slot = {0};
    CHECK(ads1299_spsc_ring_push(&ring, &overflow_slot) == -1);
    CHECK(ring.dropped == 1u);

    for (uint32_t i = 0u; i < 4u; ++i) {
        ads1299_sample_slot_t out = {0};
        CHECK(ads1299_spsc_ring_pop(&ring, &out) == 0);
        CHECK(out.sequence == 100u + i);
        CHECK(out.channels[0] == (int32_t)(i * 10u));
    }
    ads1299_sample_slot_t empty = {0};
    CHECK(ads1299_spsc_ring_pop(&ring, &empty) == -1);
}

static void test_biquad_notch_and_goertzel_ssvep(void) {
    const float fs = 250.0f;
    ads1299_biquad_coeffs_t notch50;
    CHECK(ads1299_biquad_design_notch(&notch50, fs, 50.0f, 25.0f) == 0);
    ads1299_biquad_state_t st;
    ads1299_biquad_reset(&st);

    float raw_window[500];
    float clean_window[500];
    for (size_t n = 0u; n < 750u; ++n) {
        const float t = (float)n / fs;
        /* 20 uV 12-Hz SSVEP + 8 uV 24-Hz harmonic + 40 uV 50-Hz mains interference */
        const float x = 20.0f * sinf(2.0f * 3.14159265f * 12.0f * t) +
                        8.0f * sinf(2.0f * 3.14159265f * 24.0f * t) +
                        40.0f * sinf(2.0f * 3.14159265f * 50.0f * t);
        const float y = ads1299_biquad_step(&notch50, &st, x);
        if (n >= 250u) {
            raw_window[n - 250u] = x;
            clean_window[n - 250u] = y;
        }
    }

    const float p50_before = ads1299_goertzel_power(raw_window, 500u, fs, 50.0f);
    const float p50_after = ads1299_goertzel_power(clean_window, 500u, fs, 50.0f);
    const float p12_after = ads1299_goertzel_power(clean_window, 500u, fs, 12.0f);
    CHECK(p50_before > 1400.0f);
    CHECK(p50_after < 5.0f);   /* > 25 dB 50-Hz mains attenuation */
    CHECK(p12_after > 350.0f); /* 12-Hz SSVEP preserved (~20^2 = 400) */

    const float targets[4] = {8.0f, 10.0f, 12.0f, 15.0f};
    float scores[4] = {0};
    const int winner = ads1299_ssvep_goertzel_classify(
        clean_window, 500u, fs, targets, 4u, 0.5f, scores);
    CHECK(winner == 2); /* 12.0 Hz */
}

static void test_ac_leadoff_demod_and_impedance(void) {
    /* Simulate 10 kOhm electrode + 4.99 kOhm protection resistor = 14.99 kOhm total
     * driven by ADS1299 6 nA square-wave AC lead-off at fDR/4 (62.5 Hz @ 250 SPS).
     * Fundamental current RMS = (2*sqrt(2)/pi) * 6 nA = 5.401898 nA_rms.
     * Expected fundamental voltage RMS = 14990 * 5.401898e-9 = 80.974 uV_rms
     * (peak = 114.515 uV). */
    const float v_peak_uv = 114.5150f;
    float samples[256];
    for (size_t n = 0u; n < 256u; ++n) {
        samples[n] = 500.0f + v_peak_uv * cosf(0.5f * 3.14159265f * (float)n + 0.37f);
    }
    const float rms_uv = ads1299_demod_fdr_div4_rms(samples, 256u);
    CHECK(fabsf(rms_uv - 80.974f) < 0.25f);

    double z_ohms = 0.0;
    CHECK(ads1299_estimate_electrode_impedance_ohms(
              (double)rms_uv, ADS1299_LOFF_CURRENT_6NA, 4990.0, &z_ohms) == ADS1299_OK);
    CHECK(fabs(z_ohms - 10000.0) < 50.0);
}

static void test_spatial_and_linear_bci_classifier(void) {
    const float ch[4] = {12.0f, -4.0f, 3.0f, 1.0f};
    const float csp_w[4] = {0.5f, -0.5f, 0.0f, 0.0f};
    const float proj = ads1299_spatial_project(csp_w, ch, 4u);
    CHECK(fabsf(proj - 8.0f) < 1e-5f);

    const float feats[2] = {2.0f, -1.5f};
    const float weights[3 * 2] = {
        -1.0f,  0.5f,
         2.0f, -1.0f,
         0.1f,  0.2f
    };
    const float biases[3] = {0.0f, 0.5f, -0.2f};
    float scores[3] = {0};
    const int cls = ads1299_linear_classify(feats, 2u, weights, biases, 3u, scores);
    CHECK(cls == 1);
    CHECK(fabsf(scores[1] - 6.0f) < 1e-5f);
}

int main(void) {
    test_spsc_ring_buffer();
    test_biquad_notch_and_goertzel_ssvep();
    test_ac_leadoff_demod_and_impedance();
    test_spatial_and_linear_bci_classifier();
    puts("ADS1299 embedded C11 DSP, SPSC ring buffer & on-MCU BCI tests passed");
    return 0;
}
