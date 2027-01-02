#include "ads1299_dsp.h"

#include <math.h>
#include <string.h>

#define ADS1299_DSP_PI 3.14159265358979323846f

static int is_pow2_ge2(uint32_t v) {
    return (v >= 2u) && ((v & (v - 1u)) == 0u);
}

int ads1299_spsc_ring_init(ads1299_spsc_ring_t *ring,
                           ads1299_sample_slot_t *storage,
                           uint32_t capacity_pow2) {
    if (!ring || !storage || !is_pow2_ge2(capacity_pow2)) return -1;
    ring->storage = storage;
    ring->capacity = capacity_pow2;
    ring->mask = capacity_pow2 - 1u;
    ring->head = 0u;
    ring->tail = 0u;
    ring->dropped = 0u;
    return 0;
}

uint32_t ads1299_spsc_ring_count(const ads1299_spsc_ring_t *ring) {
    if (!ring) return 0u;
    return ring->head - ring->tail;
}

int ads1299_spsc_ring_push(ads1299_spsc_ring_t *ring,
                           const ads1299_sample_slot_t *slot) {
    if (!ring || !ring->storage || !slot) return -1;
    const uint32_t head = ring->head;
    const uint32_t tail = ring->tail;
    if ((head - tail) >= ring->capacity) {
        ring->dropped++;
        return -1;
    }
    ring->storage[head & ring->mask] = *slot;
    ring->head = head + 1u;
    return 0;
}

int ads1299_spsc_ring_pop(ads1299_spsc_ring_t *ring,
                          ads1299_sample_slot_t *out_slot) {
    if (!ring || !ring->storage || !out_slot) return -1;
    const uint32_t tail = ring->tail;
    if (ring->head == tail) {
        return -1;
    }
    *out_slot = ring->storage[tail & ring->mask];
    ring->tail = tail + 1u;
    return 0;
}

static int valid_biquad_params(const ads1299_biquad_coeffs_t *out,
                               float fs_hz,
                               float freq_hz,
                               float q_factor) {
    return (out != NULL) && (fs_hz > 0.0f) && (freq_hz > 0.0f) &&
           (freq_hz < 0.5f * fs_hz) && (q_factor > 0.0f);
}

static void normalize_biquad(ads1299_biquad_coeffs_t *out,
                             float b0, float b1, float b2,
                             float a0, float a1, float a2) {
    const float inv_a0 = 1.0f / a0;
    out->b0 = b0 * inv_a0;
    out->b1 = b1 * inv_a0;
    out->b2 = b2 * inv_a0;
    out->a1 = a1 * inv_a0;
    out->a2 = a2 * inv_a0;
}

int ads1299_biquad_design_notch(ads1299_biquad_coeffs_t *out,
                                float fs_hz,
                                float notch_hz,
                                float q_factor) {
    if (!valid_biquad_params(out, fs_hz, notch_hz, q_factor)) return -1;
    const float w0 = 2.0f * ADS1299_DSP_PI * notch_hz / fs_hz;
    const float cw = cosf(w0);
    const float alpha = sinf(w0) / (2.0f * q_factor);
    normalize_biquad(out, 1.0f, -2.0f * cw, 1.0f, 1.0f + alpha, -2.0f * cw, 1.0f - alpha);
    return 0;
}

int ads1299_biquad_design_bandpass(ads1299_biquad_coeffs_t *out,
                                   float fs_hz,
                                   float center_hz,
                                   float q_factor) {
    if (!valid_biquad_params(out, fs_hz, center_hz, q_factor)) return -1;
    const float w0 = 2.0f * ADS1299_DSP_PI * center_hz / fs_hz;
    const float cw = cosf(w0);
    const float alpha = sinf(w0) / (2.0f * q_factor);
    normalize_biquad(out, alpha, 0.0f, -alpha, 1.0f + alpha, -2.0f * cw, 1.0f - alpha);
    return 0;
}

int ads1299_biquad_design_highpass(ads1299_biquad_coeffs_t *out,
                                   float fs_hz,
                                   float cutoff_hz,
                                   float q_factor) {
    if (!valid_biquad_params(out, fs_hz, cutoff_hz, q_factor)) return -1;
    const float w0 = 2.0f * ADS1299_DSP_PI * cutoff_hz / fs_hz;
    const float cw = cosf(w0);
    const float alpha = sinf(w0) / (2.0f * q_factor);
    const float half = 0.5f * (1.0f + cw);
    normalize_biquad(out, half, -(1.0f + cw), half, 1.0f + alpha, -2.0f * cw, 1.0f - alpha);
    return 0;
}

int ads1299_biquad_design_lowpass(ads1299_biquad_coeffs_t *out,
                                  float fs_hz,
                                  float cutoff_hz,
                                  float q_factor) {
    if (!valid_biquad_params(out, fs_hz, cutoff_hz, q_factor)) return -1;
    const float w0 = 2.0f * ADS1299_DSP_PI * cutoff_hz / fs_hz;
    const float cw = cosf(w0);
    const float alpha = sinf(w0) / (2.0f * q_factor);
    const float half = 0.5f * (1.0f - cw);
    normalize_biquad(out, half, 1.0f - cw, half, 1.0f + alpha, -2.0f * cw, 1.0f - alpha);
    return 0;
}

void ads1299_biquad_reset(ads1299_biquad_state_t *state) {
    if (!state) return;
    state->z1 = 0.0f;
    state->z2 = 0.0f;
}

float ads1299_biquad_step(const ads1299_biquad_coeffs_t *coeffs,
                          ads1299_biquad_state_t *state,
                          float x) {
    if (!coeffs || !state) return 0.0f;
    const float y = coeffs->b0 * x + state->z1;
    state->z1 = coeffs->b1 * x - coeffs->a1 * y + state->z2;
    state->z2 = coeffs->b2 * x - coeffs->a2 * y;
    return y;
}

void ads1299_biquad_bank8_init(ads1299_biquad_bank8_t *bank,
                               const ads1299_biquad_coeffs_t *coeffs) {
    if (!bank || !coeffs) return;
    bank->coeffs = *coeffs;
    for (size_t ch = 0u; ch < ADS1299_DSP_CHANNELS; ++ch) {
        ads1299_biquad_reset(&bank->state[ch]);
    }
}

void ads1299_biquad_bank8_step(ads1299_biquad_bank8_t *bank,
                               const float in_uv[ADS1299_DSP_CHANNELS],
                               float out_uv[ADS1299_DSP_CHANNELS]) {
    if (!bank || !in_uv || !out_uv) return;
    for (size_t ch = 0u; ch < ADS1299_DSP_CHANNELS; ++ch) {
        out_uv[ch] = ads1299_biquad_step(&bank->coeffs, &bank->state[ch], in_uv[ch]);
    }
}

float ads1299_goertzel_power(const float *samples,
                             size_t n_samples,
                             float fs_hz,
                             float target_hz) {
    if (!samples || n_samples < 4u || fs_hz <= 0.0f ||
        target_hz <= 0.0f || target_hz >= 0.5f * fs_hz) {
        return 0.0f;
    }
    const float omega = 2.0f * ADS1299_DSP_PI * target_hz / fs_hz;
    const float coeff = 2.0f * cosf(omega);
    float s0 = 0.0f;
    float s1 = 0.0f;
    float s2 = 0.0f;
    for (size_t i = 0u; i < n_samples; ++i) {
        s0 = samples[i] + coeff * s1 - s2;
        s2 = s1;
        s1 = s0;
    }
    const float power_raw = s1 * s1 + s2 * s2 - coeff * s1 * s2;
    const float scale = 2.0f / (float)n_samples;
    const float p = power_raw * scale * scale;
    return (p > 0.0f) ? p : 0.0f;
}

int ads1299_ssvep_goertzel_classify(const float *samples,
                                    size_t n_samples,
                                    float fs_hz,
                                    const float *candidate_hz,
                                    size_t n_candidates,
                                    float second_harmonic_weight,
                                    float *out_scores) {
    if (!samples || !candidate_hz || n_candidates == 0u ||
        n_samples < 8u || fs_hz <= 0.0f || second_harmonic_weight < 0.0f) {
        return -1;
    }
    int best_idx = 0;
    float best_score = -1.0f;
    for (size_t k = 0u; k < n_candidates; ++k) {
        const float f1 = candidate_hz[k];
        float score = ads1299_goertzel_power(samples, n_samples, fs_hz, f1);
        const float f2 = 2.0f * f1;
        if (second_harmonic_weight > 0.0f && f2 < 0.5f * fs_hz) {
            score += second_harmonic_weight *
                     ads1299_goertzel_power(samples, n_samples, fs_hz, f2);
        }
        if (out_scores) out_scores[k] = score;
        if (score > best_score) {
            best_score = score;
            best_idx = (int)k;
        }
    }
    return best_idx;
}

float ads1299_demod_fdr_div4_rms(const float *samples, size_t n_samples) {
    if (!samples || n_samples < 4u) return 0.0f;
    /* Remove DC mean first, then correlate with exact fDR/4 quadrature basis:
     * cos(pi/2 * n) = [1, 0, -1, 0, ...], sin(pi/2 * n) = [0, 1, 0, -1, ...]. */
    const size_t n_aligned = (n_samples / 4u) * 4u;
    if (n_aligned == 0u) return 0.0f;

    float mean = 0.0f;
    for (size_t i = 0u; i < n_aligned; ++i) mean += samples[i];
    mean /= (float)n_aligned;

    float acc_i = 0.0f;
    float acc_q = 0.0f;
    for (size_t i = 0u; i < n_aligned; i += 4u) {
        acc_i += (samples[i] - mean) - (samples[i + 2u] - mean);
        acc_q += (samples[i + 1u] - mean) - (samples[i + 3u] - mean);
    }
    /* Peak amplitude A = (2 / N) * sqrt(I^2 + Q^2); RMS = A / sqrt(2) = sqrt(2)/N * hypot(I, Q). */
    const float mag = sqrtf(acc_i * acc_i + acc_q * acc_q);
    return (1.41421356237f * mag) / (float)n_aligned;
}

float ads1299_spatial_project(const float *weights,
                              const float *channels_uv,
                              size_t n_channels) {
    if (!weights || !channels_uv || n_channels == 0u) return 0.0f;
    float acc = 0.0f;
    for (size_t i = 0u; i < n_channels; ++i) {
        acc += weights[i] * channels_uv[i];
    }
    return acc;
}

int ads1299_linear_classify(const float *features,
                            size_t n_features,
                            const float *class_weights,
                            const float *class_biases,
                            size_t n_classes,
                            float *out_scores) {
    if (!features || !class_weights || !class_biases ||
        n_features == 0u || n_classes < 2u) {
        return -1;
    }
    int best = 0;
    float best_score = -1.0e30f;
    for (size_t c = 0u; c < n_classes; ++c) {
        float s = class_biases[c];
        const float *w = &class_weights[c * n_features];
        for (size_t j = 0u; j < n_features; ++j) {
            s += w[j] * features[j];
        }
        if (out_scores) out_scores[c] = s;
        if (c == 0u || s > best_score) {
            best_score = s;
            best = (int)c;
        }
    }
    return best;
}
