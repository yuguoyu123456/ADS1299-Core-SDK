#ifndef ADS1299_H
#define ADS1299_H

#include <stddef.h>
#include <stdint.h>

#include "ads1299_port.h"
#include "ads1299_regs.h"
#include "ads1299_model.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ADS1299_CORE_VERSION_MAJOR 2u
#define ADS1299_CORE_VERSION_MINOR 0u
#define ADS1299_CORE_VERSION_PATCH 0u

/**
 * @file ads1299.h
 * @brief Portable, controller-independent ADS1299-x device API.
 *
 * Primary specification: Texas Instruments ADS1299-x datasheet SBAS499C.
 * This layer owns command framing, register access, configuration, frame
 * decoding and engineering diagnostics; platform ports only provide SPI/GPIO
 * and delays.
 */

typedef enum {
    ADS1299_OK = 0,
    ADS1299_EINVAL = -1,
    ADS1299_EIO = -2,
    ADS1299_ETIMEOUT = -3,
    ADS1299_ESTATE = -4,
    ADS1299_EVERIFY = -5
} ads1299_status_t;

/** One decoded ADS1299 conversion frame: 24-bit status + up to 8 channels. */
typedef struct {
    uint8_t status[ADS1299_STATUS_BYTES];
    int32_t channel[ADS1299_CHANNEL_COUNT];
} ads1299_frame_t;

/** Device identity decoded from the read-only ID register. */
typedef struct {
    uint8_t raw;
    uint8_t revision;
    uint8_t device_code;
    uint8_t channel_code;
    uint8_t channel_count; /* 4, 6, 8, or 0 if unexpected */
    uint8_t is_ads1299_family;
} ads1299_device_id_t;

/** Snapshot of every user-visible register from ID (0x00) through CONFIG4. */
typedef struct {
    uint8_t value[ADS1299_REGISTER_COUNT];
} ads1299_register_dump_t;

/** Restorable configuration image. Read-only status bytes are retained for
 * diagnostics but ignored by ads1299_apply_configuration(). */
typedef struct {
    uint8_t value[ADS1299_REGISTER_COUNT];
} ads1299_configuration_t;

/** Complete CONFIG2 test-signal generator configuration. */
typedef struct {
    uint8_t use_internal_source; /* 0=external test source, 1=internal generator */
    uint8_t amplitude_x2;        /* CAL_AMP: 0=1x, 1=2x */
    uint8_t frequency_code;      /* ADS1299_TEST_FREQ_*; reserved code rejected */
} ads1299_test_signal_config_t;

/** BIAS/reference configuration covering all writable CONFIG3 BIAS fields. */
typedef struct {
    uint8_t enable_reference_buffer;
    uint8_t use_internal_bias_reference;
    uint8_t enable_bias_buffer;
    uint8_t enable_bias_measurement;
    uint8_t enable_bias_leadoff_sense;
    uint8_t positive_sense_mask;
    uint8_t negative_sense_mask;
} ads1299_bias_config_t;

/** Electrode lead-off generator/comparator configuration. */
typedef struct {
    uint8_t comparator_threshold_code;
    uint8_t current_code;
    uint8_t frequency_code;
    uint8_t positive_sense_mask;
    uint8_t negative_sense_mask;
    uint8_t current_flip_mask;
    uint8_t enable_comparators;
} ads1299_leadoff_config_t;

/** Latest lead-off status read directly from the status registers. */
typedef struct {
    uint8_t positive_off_mask;
    uint8_t negative_off_mask;
    uint8_t bias_off;
} ads1299_leadoff_status_t;

/**
 * Portable ADS1299-x handle.
 * channel_count becomes 4/6/8 after ads1299_read_device_id() succeeds on an
 * ADS1299-family device; zero means not yet identified. standby_mode mirrors
 * entry/exit through the driver's named STANDBY/WAKEUP helpers.
 */
typedef struct {
    ads1299_port_t port;
    uint8_t continuous_mode;
    uint8_t standby_mode;
    uint8_t channel_count;
} ads1299_t;

/* Lifecycle and commands */
ads1299_status_t ads1299_init(ads1299_t *dev, const ads1299_port_t *port);
ads1299_status_t ads1299_command(ads1299_t *dev, uint8_t command);
ads1299_status_t ads1299_hardware_reset(ads1299_t *dev);
ads1299_status_t ads1299_reset_command(ads1299_t *dev);
ads1299_status_t ads1299_start(ads1299_t *dev);
ads1299_status_t ads1299_stop(ads1299_t *dev);
ads1299_status_t ads1299_rdatac(ads1299_t *dev);
ads1299_status_t ads1299_sdatac(ads1299_t *dev);

/* Raw/expert register access. These functions intentionally do not normalize
 * reserved bits or field semantics. Prefer the safe/strict field
 * and register APIs for application configuration. */
ads1299_status_t ads1299_read_register(ads1299_t *dev, uint8_t address, uint8_t *value);
ads1299_status_t ads1299_write_register(ads1299_t *dev, uint8_t address, uint8_t value);
ads1299_status_t ads1299_read_registers(ads1299_t *dev, uint8_t address,
                                        uint8_t *values, size_t count);
ads1299_status_t ads1299_write_registers(ads1299_t *dev, uint8_t address,
                                         const uint8_t *values, size_t count);
ads1299_status_t ads1299_update_register_bits(ads1299_t *dev, uint8_t address,
                                              uint8_t mask, uint8_t value);
ads1299_status_t ads1299_verify_register(ads1299_t *dev, uint8_t address,
                                         uint8_t expected, uint8_t mask,
                                         uint8_t *actual);
/** Read ID and cache the physical 4/6/8-channel count in dev on success. */
ads1299_status_t ads1299_read_device_id(ads1299_t *dev, ads1299_device_id_t *id);
ads1299_status_t ads1299_read_register_dump(ads1299_t *dev,
                                            ads1299_register_dump_t *dump);
ads1299_status_t ads1299_read_configuration(ads1299_t *dev,
                                            ads1299_configuration_t *configuration);
ads1299_status_t ads1299_apply_configuration(ads1299_t *dev,
                                             const ads1299_configuration_t *configuration,
                                             int verify_after_write);

/* Global clock / sampling / topology */
ads1299_status_t ads1299_set_data_rate(ads1299_t *dev, uint8_t dr_code);
ads1299_status_t ads1299_set_clock_output(ads1299_t *dev, int enable);
ads1299_status_t ads1299_set_daisy_chain_mode(ads1299_t *dev, int enable);
ads1299_status_t ads1299_set_single_shot_mode(ads1299_t *dev, int enable);

/* Channel configuration. gain_code uses ADS1299_GAIN_* register-bit constants
 * for backward compatibility; the field model exposes ADS1299_GAIN_CODE_* for
 * unshifted generic field APIs. */
ads1299_status_t ads1299_set_channel(ads1299_t *dev, uint8_t channel_1_to_8,
                                     uint8_t gain_code, uint8_t mux_code,
                                     int srb2, int power_down);
ads1299_status_t ads1299_power_down_channel(ads1299_t *dev,
                                            uint8_t channel_1_to_8);
ads1299_status_t ads1299_set_srb1(ads1299_t *dev, int enable);
ads1299_status_t ads1299_set_channel_srb2(ads1299_t *dev,
                                          uint8_t channel_1_to_8, int enable);

/* Reference / BIAS */
ads1299_status_t ads1299_configure_bias(ads1299_t *dev,
                                        const ads1299_bias_config_t *config);
ads1299_status_t ads1299_read_bias_status(ads1299_t *dev, uint8_t *bias_off);

/* Lead-off */
ads1299_status_t ads1299_configure_lead_off(ads1299_t *dev,
                                            const ads1299_leadoff_config_t *config);
ads1299_status_t ads1299_read_lead_off_status(ads1299_t *dev,
                                              ads1299_leadoff_status_t *status);

/* CONFIG2 test source and diagnostic profiles */
/** Checked builder: rejects every TI-invalid field code. */
ads1299_status_t ads1299_build_test_config2(
    const ads1299_test_signal_config_t *config, uint8_t *value);
/**
 * Backward-compatible byte-returning builder. For new code use
 * ads1299_build_test_config2() so invalid input can be reported explicitly.
 */
uint8_t ads1299_make_test_config2(const ads1299_test_signal_config_t *config);
/** Program all meaningful CONFIG2 test-generator fields. */
ads1299_status_t ads1299_configure_test_signal(
    ads1299_t *dev, const ads1299_test_signal_config_t *config);
/** Backward-compatible convenience builder for the internal generator. */
uint8_t ads1299_make_internal_test_config2(int amplitude_x2, uint8_t freq_code);
ads1299_status_t ads1299_configure_internal_test(ads1299_t *dev,
                                                 uint8_t gain_code,
                                                 int amplitude_x2,
                                                 uint8_t freq_code);
ads1299_status_t ads1299_configure_input_short_test(ads1299_t *dev,
                                                    uint8_t gain_code);

/* ADS1299 GPIO */
ads1299_status_t ads1299_gpio_configure(ads1299_t *dev, uint8_t direction_mask,
                                        uint8_t output_value_mask);
ads1299_status_t ads1299_gpio_write(ads1299_t *dev, uint8_t output_value_mask);
ads1299_status_t ads1299_gpio_read(ads1299_t *dev, uint8_t *pin_state_mask);

/* Variant-aware acquisition. The cached ID selects 15/21/27 bytes for
 * ADS1299-4/-6/-8; before ID probing the compatibility default is 8 channels. */
ads1299_status_t ads1299_read_frame_continuous(ads1299_t *dev,
                                               ads1299_frame_t *frame);
ads1299_status_t ads1299_read_frame_rdata(ads1299_t *dev,
                                          ads1299_frame_t *frame);

/* Numeric conversion */
int32_t ads1299_sign_extend24(uint32_t value24);
/** SBAS499C Equation 8 quantizer step: VREF / (Gain * 2^23). */
double ads1299_lsb_volts_equation8(double vref_volts, double gain);
/** Convert signed ADC code using the Equation-8 LSB definition. */
double ads1299_code_to_volts_equation8(int32_t code,
                                        double vref_volts,
                                        double gain);
/**
 * Convert signed ADC code using positive-full-scale endpoint normalization:
 * VREF / (Gain * (2^23-1)). This matches TI Table-9/E2E endpoint-style
 * guidance and is retained as the historical project convention.
 */
double ads1299_code_to_volts_positive_fs(int32_t code,
                                         double vref_volts,
                                         double gain);
/** Backward-compatible alias of ads1299_code_to_volts_positive_fs(). */
double ads1299_code_to_volts(int32_t code, double vref_volts, double gain);
double ads1299_code_to_microvolts(int32_t code, double vref_volts, double gain);

/* Multi-device topology. Cascaded devices retain independent CS lines. A
 * daisy-chain conversion frame is ordered device 1 first, as specified by TI. */
#define ADS1299_MAX_CHAIN_DEVICES 8u

typedef struct {
    ads1299_t **devices;
    size_t count;
} ads1299_group_t;

typedef struct {
    ads1299_variant_t variant;
    ads1299_frame_t frame;
} ads1299_chain_frame_t;

ads1299_status_t ads1299_group_init(ads1299_group_t *group,
                                    ads1299_t **devices,
                                    size_t count);
ads1299_status_t ads1299_group_command(ads1299_group_t *group, uint8_t command);
ads1299_status_t ads1299_group_apply_configuration(
    ads1299_group_t *group,
    const ads1299_configuration_t *configuration,
    int verify_after_write);
/** Probe and cache device IDs across an independent-CS ADS1299 group (1..8 chips). */
ads1299_status_t ads1299_group_probe_ids(ads1299_group_t *group,
                                         ads1299_device_id_t *ids);
/** Sweep one continuous-mode DRDY sample across all independent-CS devices in group. */
ads1299_status_t ads1299_group_read_frames_continuous(ads1299_group_t *group,
                                                      ads1299_frame_t *frames);
/** Sweep one RDATA command-mode sample across all independent-CS devices in group. */
ads1299_status_t ads1299_group_read_frames_rdata(ads1299_group_t *group,
                                                 ads1299_frame_t *frames);
/** Flatten active variant-aware channels of a multi-chip sweep into a contiguous array (8..64 CH). */
ads1299_status_t ads1299_group_flatten_channels(const ads1299_group_t *group,
                                                const ads1299_frame_t *frames,
                                                int32_t *out_channels,
                                                size_t max_channels,
                                                size_t *out_count);
size_t ads1299_daisy_frame_bytes(const ads1299_variant_t *variants, size_t count);
ads1299_status_t ads1299_decode_daisy_frame(
    const uint8_t *raw,
    size_t raw_len,
    const ads1299_variant_t *variants,
    size_t count,
    ads1299_chain_frame_t *frames);
ads1299_status_t ads1299_read_daisy_frame_continuous(
    ads1299_t *head,
    const ads1299_variant_t *variants,
    size_t count,
    ads1299_chain_frame_t *frames);

/* Runtime and validated register API. */
ads1299_status_t ads1299_wakeup(ads1299_t *dev);
ads1299_status_t ads1299_standby(ads1299_t *dev);
ads1299_status_t ads1299_set_power_down(ads1299_t *dev, int power_down);
ads1299_status_t ads1299_start_pin(ads1299_t *dev);
ads1299_status_t ads1299_stop_pin(ads1299_t *dev);
ads1299_status_t ads1299_wait_drdy(ads1299_t *dev,
                                   uint32_t timeout_us,
                                   uint32_t poll_interval_us);

/**
 * Variant used by device-oriented high-level APIs. After ID probing this is
 * the detected ADS1299-4/-6/-8 variant. Before ID probing the historical
 * eight-channel surface is preserved by returning ADS1299_VARIANT_8CH.
 */
ads1299_variant_t ads1299_effective_variant(const ads1299_t *dev);

/**
 * Read and decode one machine-readable field. Forbidden/reserved field states
 * are reported as ADS1299_EVERIFY instead of being silently accepted.
 */
ads1299_status_t ads1299_read_field(ads1299_t *dev,
                                    ads1299_field_id_t field,
                                    uint8_t channel_1_to_8,
                                    ads1299_variant_t variant,
                                    uint8_t *code);

/**
 * Normalizing safe write. The requested byte is sanitized through the TI
 * register model before WREG: prescribed reserved bits and variant masks are
 * normalized, while read-only/unavailable registers and forbidden semantic
 * encodings are rejected. `written_value` returns the actual WREG byte.
 */
ads1299_status_t ads1299_safe_write_register(ads1299_t *dev,
                                             uint8_t address,
                                             uint8_t requested,
                                             ads1299_variant_t variant,
                                             uint8_t *written_value);
ads1299_status_t ads1299_safe_write_registers(ads1299_t *dev,
                                              uint8_t address,
                                              const uint8_t *requested,
                                              size_t count,
                                              ads1299_variant_t variant,
                                              uint8_t *written_values);

/**
 * Strict write: the caller-provided byte must already be exactly datasheet
 * valid. Nothing is normalized. Any wrong reserved bit, unavailable variant
 * bit, read-only register, or TI do-not-use encoding rejects the complete call
 * before SPI I/O. Use this when configuration errors must never be hidden.
 */
ads1299_status_t ads1299_strict_write_register(ads1299_t *dev,
                                               uint8_t address,
                                               uint8_t value,
                                               ads1299_variant_t variant);
ads1299_status_t ads1299_strict_write_registers(ads1299_t *dev,
                                                uint8_t address,
                                                const uint8_t *values,
                                                size_t count,
                                                ads1299_variant_t variant);

ads1299_status_t ads1299_safe_update_register_bits(ads1299_t *dev,
                                                   uint8_t address,
                                                   uint8_t mask,
                                                   uint8_t value,
                                                   ads1299_variant_t variant,
                                                   uint8_t *written_value);

ads1299_status_t ads1299_safe_write_field(ads1299_t *dev,
                                          ads1299_field_id_t field,
                                          uint8_t channel_1_to_8,
                                          uint8_t code,
                                          ads1299_variant_t variant,
                                          uint8_t *written_register_value);

/* Variant-aware frame API. */
typedef struct {
    uint8_t header_nibble;      /* Must be 0xC for a valid ADS1299 status word. */
    uint8_t loff_statp;         /* Positive lead-off status bits, CH1 = bit0. */
    uint8_t loff_statn;         /* Negative lead-off status bits, CH1 = bit0. */
    uint8_t gpio_data;          /* GPIO1..GPIO4 state in bits0..3. */
    uint8_t header_valid;
} ads1299_frame_status_t;

/** Return the expected byte count for one conversion frame of a 4/6/8-ch part. */
size_t ads1299_frame_bytes_for_variant(ads1299_variant_t variant);

/** Decode the TI 24-bit status field: 1100 + LOFF_STATP + LOFF_STATN + GPIO[7:4]. */
ads1299_status_t ads1299_decode_frame_status(const uint8_t raw_status[ADS1299_STATUS_BYTES],
                                             ads1299_variant_t variant,
                                             ads1299_frame_status_t *status);

/**
 * Decode a complete conversion frame for the selected ADS1299-x variant.
 * The destination always has room for eight channels; unused channels are zeroed.
 */
ads1299_status_t ads1299_decode_frame_variant(const uint8_t *raw,
                                              size_t raw_len,
                                              ads1299_variant_t variant,
                                              ads1299_frame_t *frame,
                                              ads1299_frame_status_t *status);

/* Diagnostic API. */
/* TI SBAS499C Equation 3 temperature-sensor transfer constants. */
#define ADS1299_TEMP_SENSOR_25C_UV       145300.0
#define ADS1299_TEMP_SENSOR_UV_PER_C     490.0
#define ADS1299_TEMP_SENSOR_REFERENCE_C  25.0

/**
 * Convert the input-referred differential temperature-sensor reading, already
 * scaled to microvolts, to degrees Celsius using SBAS499C Equation 3.
 * Note: TI states that device self-heating can make this exceed PCB ambient.
 */
ads1299_status_t ads1299_temperature_c_from_microvolts(double sensor_uv,
                                                        double *temperature_c);

/**
 * Return the differential voltage presented to the ADC when MUX=MVDD.
 * SBAS499C: channels 1,2,5,6,7,8 -> 0.5*(AVDD+AVSS); channels 3,4 -> DVDD/4.
 * This is the internal MUX stimulus, not a generic reconstruction of a rail.
 */
ads1299_status_t ads1299_mvdd_mux_input_volts(uint8_t channel_1_to_8,
                                               double avdd_v,
                                               double avss_v,
                                               double dvdd_v,
                                               double *mux_input_v);

/** Configure one channel to the on-chip temperature sensor MUX. */
ads1299_status_t ads1299_configure_temperature_measurement(
    ads1299_t *dev,
    uint8_t channel_1_to_8,
    uint8_t gain_code);

/**
 * Configure one channel to the on-chip MVDD supply-measurement MUX at gain=1,
 * matching TI's recommendation to avoid PGA saturation during supply checks.
 */
ads1299_status_t ads1299_configure_supply_measurement(
    ads1299_t *dev,
    uint8_t channel_1_to_8);

/**
 * Compute an 8-bit bitmask (CH1 = bit0) of active channels whose absolute ADC
 * code meets or exceeds `threshold_code` (pass 0 to use 99.5% of full scale).
 */
ads1299_status_t ads1299_frame_rail_mask(const ads1299_frame_t *frame,
                                         ads1299_variant_t variant,
                                         int32_t threshold_code,
                                         uint8_t *rail_mask);

/** Return nominal TI SBAS499C lead-off excitation current magnitude in Amperes (6 nA, 24 nA, 6 uA, 24 uA). */
ads1299_status_t ads1299_leadoff_current_amps(uint8_t current_code,
                                              double *current_amps);

/**
 * Estimate electrode contact impedance (Ohms) from measured fundamental RMS
 * AC lead-off voltage (`fundamental_uv_rms`), accounting for ADS1299's
 * square-wave current fundamental RMS = (2*sqrt(2)/pi) * I_LOFF and subtracting
 * external series protection resistance (`series_protection_ohms`, e.g. 4990 Ohm).
 */
ads1299_status_t ads1299_estimate_electrode_impedance_ohms(
    double fundamental_uv_rms,
    uint8_t current_code,
    double series_protection_ohms,
    double *impedance_ohms);
#ifdef __cplusplus
}
#endif

#endif /* ADS1299_H */
