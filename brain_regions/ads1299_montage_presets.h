#ifndef ADS1299_MONTAGE_PRESETS_H
#define ADS1299_MONTAGE_PRESETS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @file ads1299_montage_presets.h
 * @brief Zero-heap C11 ACNS-2016 10-20 / 10-10 electrode label presets for
 *        8-, 16-, 32-, and 64-channel ADS1299-Core-SDK systems.
 *
 * Scientific caution: Scalp electrode labels standardize cranial sensor
 * positions; they do not represent 1-to-1 isolated Brodmann cortical areas.
 */

typedef enum {
    ADS1299_MONTAGE_GENERAL_8CH = 0,
    ADS1299_MONTAGE_SSVEP_8CH = 1,
    ADS1299_MONTAGE_MOTOR_IMAGERY_8CH = 2,
    ADS1299_MONTAGE_P300_8CH = 3,
    ADS1299_MONTAGE_EAR_EEG_8CH = 4,
    ADS1299_MONTAGE_RESEARCH_16CH = 5,
    ADS1299_MONTAGE_DENSE_32CH = 6,
    ADS1299_MONTAGE_FULL_64CH = 7
} ads1299_montage_id_t;

typedef struct {
    ads1299_montage_id_t id;
    const char *slug;
    uint8_t ads1299_devices;
    uint8_t channel_count;
    const char *const *labels;
} ads1299_montage_descriptor_t;

static const char *const k_ads1299_montage_general_8ch[8] = {
    "Fp1", "Fp2", "C3", "C4", "P7", "P8", "O1", "O2"
};

static const char *const k_ads1299_montage_ssvep_8ch[8] = {
    "PO7", "PO3", "POz", "PO4", "PO8", "O1", "Oz", "O2"
};

static const char *const k_ads1299_montage_mi_8ch[8] = {
    "FC3", "FCz", "FC4", "C3", "Cz", "C4", "CP3", "CP4"
};

static const char *const k_ads1299_montage_p300_8ch[8] = {
    "Fz", "Cz", "P3", "Pz", "P4", "PO7", "PO8", "Oz"
};

static const char *const k_ads1299_montage_ear_8ch[8] = {
    "FT7", "T7", "TP7", "TP9", "FT8", "T8", "TP8", "TP10"
};

static const char *const k_ads1299_montage_research_16ch[16] = {
    "Fp1", "Fp2", "F7", "F3", "Fz", "F4", "F8", "C3",
    "Cz",  "C4",  "P7", "P3", "Pz", "P4", "O1", "O2"
};

static const char *const k_ads1299_montage_dense_32ch[32] = {
    "Fp1", "Fp2", "AF3", "AF4", "F7",  "F3",  "Fz",  "F4",
    "F8",  "FC5", "FC1", "FC2", "FC6", "T7",  "C3",  "Cz",
    "C4",  "T8",  "CP5", "CP1", "CP2", "CP6", "P7",  "P3",
    "Pz",  "P4",  "P8",  "PO3", "POz", "PO4", "O1",  "O2"
};

static const char *const k_ads1299_montage_full_64ch[64] = {
    "Fp1", "Fpz", "Fp2", "AF7", "AF3", "AFz", "AF4", "AF8",
    "F7",  "F5",  "F3",  "F1",  "Fz",  "F2",  "F4",  "F6",
    "F8",  "FT9", "FT7", "FC5", "FC3", "FC1", "FCz", "FC2",
    "FC4", "FC6", "FT8", "FT10","T7",  "C5",  "C3",  "C1",
    "Cz",  "C2",  "C4",  "C6",  "T8",  "TP9", "TP7", "CP5",
    "CP3", "CP1", "CPz", "CP2", "CP4", "CP6", "TP8", "TP10",
    "P7",  "P5",  "P3",  "P1",  "Pz",  "P2",  "P4",  "P6",
    "P8",  "PO7", "PO3", "POz", "PO4", "PO8", "O1",  "O2"
};

static inline const ads1299_montage_descriptor_t *ads1299_get_montage_preset(
    ads1299_montage_id_t id)
{
    static const ads1299_montage_descriptor_t k_table[] = {
        {ADS1299_MONTAGE_GENERAL_8CH, "general_8ch", 1u, 8u, k_ads1299_montage_general_8ch},
        {ADS1299_MONTAGE_SSVEP_8CH, "ssvep_8ch", 1u, 8u, k_ads1299_montage_ssvep_8ch},
        {ADS1299_MONTAGE_MOTOR_IMAGERY_8CH, "motor_imagery_8ch", 1u, 8u, k_ads1299_montage_mi_8ch},
        {ADS1299_MONTAGE_P300_8CH, "p300_8ch", 1u, 8u, k_ads1299_montage_p300_8ch},
        {ADS1299_MONTAGE_EAR_EEG_8CH, "ear_eeg_8ch", 1u, 8u, k_ads1299_montage_ear_8ch},
        {ADS1299_MONTAGE_RESEARCH_16CH, "research_16ch", 2u, 16u, k_ads1299_montage_research_16ch},
        {ADS1299_MONTAGE_DENSE_32CH, "dense_32ch", 4u, 32u, k_ads1299_montage_dense_32ch},
        {ADS1299_MONTAGE_FULL_64CH, "full_64ch", 8u, 64u, k_ads1299_montage_full_64ch}
    };
    const size_t count = sizeof(k_table) / sizeof(k_table[0]);
    for (size_t i = 0u; i < count; ++i) {
        if (k_table[i].id == id) {
            return &k_table[i];
        }
    }
    return NULL;
}

static inline const char *ads1299_montage_channel_label(
    ads1299_montage_id_t id,
    uint8_t zero_based_channel)
{
    const ads1299_montage_descriptor_t *desc = ads1299_get_montage_preset(id);
    if (desc == NULL || zero_based_channel >= desc->channel_count) {
        return NULL;
    }
    return desc->labels[zero_based_channel];
}

#ifdef __cplusplus
}
#endif

#endif /* ADS1299_MONTAGE_PRESETS_H */
