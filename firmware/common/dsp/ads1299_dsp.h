#ifndef ADS1299_DSP_H
#define ADS1299_DSP_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @file ads1299_dsp.h
 * @brief Portable, zero-malloc C11 embedded streaming DSP, ISR-safe SPSC ring
 *        buffer, AC lead-off demodulator, and on-MCU BCI inference primitives.
 *
 * Designed for deterministic execution across Cortex-M, RISC-V, Xtensa, and
 * Linux SBC targets without heap allocation or vendor DSP libraries.
 */

#define ADS1299_DSP_CHANNELS 8u

/** Single raw/timestamped 8-channel ADS1299 sample slot for ISR -> main decoupling. */
typedef struct {
    uint32_t sequence;
    uint32_t timestamp_us;
    uint8_t status[3];
    uint8_t flags;
    int32_t channels[ADS1299_DSP_CHANNELS];
} ads1299_sample_slot_t;

/**
 * Lock-free Single-Producer Single-Consumer (SPSC) power-of-two ring buffer.
 * Safe between one DRDY ISR producer (`push`) and one background task consumer
 * (`pop`) because `head` is written only by producer and `tail` only by consumer.
 */
typedef struct {
    ads1299_sample_slot_t *storage;
    uint32_t capacity;       /* Must be a power of two >= 2. */
    uint32_t mask;
    volatile uint32_t head;  /* Monotonic producer write index. */
    volatile uint32_t tail;  /* Monotonic consumer read index. */
    volatile uint32_t dropped;
} ads1299_spsc_ring_t;

int ads1299_spsc_ring_init(ads1299_spsc_ring_t *ring,
                           ads1299_sample_slot_t *storage,
                           uint32_t capacity_pow2);
uint32_t ads1299_spsc_ring_count(const ads1299_spsc_ring_t *ring);
int ads1299_spsc_ring_push(ads1299_spsc_ring_t *ring,
                           const ads1299_sample_slot_t *slot);
int ads1299_spsc_ring_pop(ads1299_spsc_ring_t *ring,
                          ads1299_sample_slot_t *out_slot);

/** Normalized Direct-Form II Transposed biquad filter coefficients (a0 = 1). */
typedef struct {
    float b0;
    float b1;
    float b2;
    float a1;
    float a2;
} ads1299_biquad_coeffs_t;

typedef struct {
    float z1;
    float z2;
} ads1299_biquad_state_t;

/** 8-channel parallel biquad filter bank sharing one coefficient stage. */
typedef struct {
    ads1299_biquad_coeffs_t coeffs;
    ads1299_biquad_state_t state[ADS1299_DSP_CHANNELS];
} ads1299_biquad_bank8_t;

int ads1299_biquad_design_notch(ads1299_biquad_coeffs_t *out,
                                float fs_hz,
                                float notch_hz,
                                float q_factor);
int ads1299_biquad_design_bandpass(ads1299_biquad_coeffs_t *out,
                                   float fs_hz,
                                   float center_hz,
                                   float q_factor);
int ads1299_biquad_design_highpass(ads1299_biquad_coeffs_t *out,
                                   float fs_hz,
                                   float cutoff_hz,
                                   float q_factor);
int ads1299_biquad_design_lowpass(ads1299_biquad_coeffs_t *out,
                                  float fs_hz,
                                  float cutoff_hz,
                                  float q_factor);

void ads1299_biquad_reset(ads1299_biquad_state_t *state);
float ads1299_biquad_step(const ads1299_biquad_coeffs_t *coeffs,
                          ads1299_biquad_state_t *state,
                          float x);

void ads1299_biquad_bank8_init(ads1299_biquad_bank8_t *bank,
                               const ads1299_biquad_coeffs_t *coeffs);
void ads1299_biquad_bank8_step(ads1299_biquad_bank8_t *bank,
                               const float in_uv[ADS1299_DSP_CHANNELS],
                               float out_uv[ADS1299_DSP_CHANNELS]);

/**
 * Exact single-bin Goertzel power estimator: returns (2/N)^2 * |X(f_target)|^2
 * (~ A^2 for a pure sinusoid A*sin(2*pi*f*t)), zero FFT lookup tables required.
 */
float ads1299_goertzel_power(const float *samples,
                             size_t n_samples,
                             float fs_hz,
                             float target_hz);

/**
 * Multi-target on-MCU SSVEP classifier summing fundamental + 2nd harmonic
 * Goertzel power across `n_candidates` stimulus frequencies. Returns winning
 * candidate index (0..n_candidates-1), or -1 on invalid arguments.
 */
int ads1299_ssvep_goertzel_classify(const float *samples,
                                    size_t n_samples,
                                    float fs_hz,
                                    const float *candidate_hz,
                                    size_t n_candidates,
                                    float second_harmonic_weight,
                                    float *out_scores);

/**
 * Synchronous 4-sample quadrature demodulator for TI ADS1299 `fDR / 4`
 * AC lead-off impedance sensing (e.g., 62.5 Hz at 250 SPS).
 * Returns fundamental RMS amplitude (same units as `samples`, e.g. uV_rms),
 * ready to pass into `ads1299_estimate_electrode_impedance_ohms()`.
 */
float ads1299_demod_fdr_div4_rms(const float *samples, size_t n_samples);

/** Apply one spatial filter projection w^T * x across `n_channels`. */
float ads1299_spatial_project(const float *weights,
                              const float *channels_uv,
                              size_t n_channels);

/**
 * Multi-class linear discriminant (LDA / linear SVM) classifier:
 * selects argmax_k ( dot(weights[k * n_features ..], features) + biases[k] ).
 */
int ads1299_linear_classify(const float *features,
                            size_t n_features,
                            const float *class_weights,
                            const float *class_biases,
                            size_t n_classes,
                            float *out_scores);

#ifdef __cplusplus
}
#endif

#endif /* ADS1299_DSP_H */
