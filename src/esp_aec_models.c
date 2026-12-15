#include <stddef.h>
#include "esp_log.h"
#include "esp_aec_models.h"
#include "sdkconfig.h"

/*
 * This file is shipped as source and compiled with the application's sdkconfig.
 * ESP_SR_AEC_LINK_<ENGINE> come from sr_engines.cmake: an engine that is not
 * referenced here is never pulled out of libaecnet.a, nor are its NN backends.
 */
#if defined(CONFIG_IDF_TARGET_ESP32S3) || defined(CONFIG_IDF_TARGET_ESP32S31) || defined(CONFIG_IDF_TARGET_ESP32P4)
#if ESP_SR_AEC_LINK_SR_AEC
extern const esp_aec_iface_t esp_aec_sr_s16;
extern const esp_aec_iface_t esp_aec_sr_f32;
#endif
#if ESP_SR_AEC_LINK_VCAEC
extern const esp_aec_iface_t esp_aec_vc;
#endif
#if ESP_SR_AEC_LINK_DR_AEC
extern const esp_aec_iface_t esp_aec_diag_dr;
#endif
#if ESP_SR_AEC_LINK_AECNET1
extern const esp_aec_iface_t esp_aec_aecnet1;
#endif
#else
#if ESP_SR_AEC_LINK_SR_AEC
extern const esp_aec_iface_t esp_aec_sr_s32;
#endif
#endif

static const char *TAG = "esp_aec_models";

const esp_aec_iface_t *esp_aec_handle_from_mode(aec_mode_t mode)
{
#if defined(CONFIG_IDF_TARGET_ESP32S3) || defined(CONFIG_IDF_TARGET_ESP32S31) || defined(CONFIG_IDF_TARGET_ESP32P4)
    switch (mode) {
    case AEC_MODE_SR_LOW_COST:
    case AEC_MODE_FD_LOW_COST:
#if ESP_SR_AEC_LINK_SR_AEC
        return &esp_aec_sr_s16;
#else
        ESP_LOGE(TAG, "%s: SR_AEC engine is not linked, enable CONFIG_SR_AEC_SR in menuconfig",
                 aec_get_mode_string(mode));
        return NULL;
#endif
    case AEC_MODE_SR_HIGH_PERF:
    case AEC_MODE_FD_HIGH_PERF:
#if ESP_SR_AEC_LINK_SR_AEC
        return &esp_aec_sr_f32;
#else
        ESP_LOGE(TAG, "%s: SR_AEC engine is not linked, enable CONFIG_SR_AEC_SR in menuconfig",
                 aec_get_mode_string(mode));
        return NULL;
#endif
    case AEC_MODE_VOIP_LOW_COST:
    case AEC_MODE_VOIP_HIGH_PERF:
#if ESP_SR_AEC_LINK_VCAEC
        return &esp_aec_vc;
#else
        ESP_LOGE(TAG, "%s: VCAEC engine is not linked, enable CONFIG_SR_AEC_VC in menuconfig",
                 aec_get_mode_string(mode));
        return NULL;
#endif
    case AEC_MODE_DR_LOW_COST:
    case AEC_MODE_DR_HIGH_PERF:
#if ESP_SR_AEC_LINK_DR_AEC
        return &esp_aec_diag_dr;
#else
        ESP_LOGE(TAG, "%s: DR_AEC engine is not linked, enable CONFIG_SR_AEC_DR in menuconfig",
                 aec_get_mode_string(mode));
        return NULL;
#endif
    case AEC_MODE_AECNET1:
#if ESP_SR_AEC_LINK_AECNET1
        return &esp_aec_aecnet1;
#else
        ESP_LOGE(TAG, "%s: AECNET1 engine is not linked, select CONFIG_SR_AECN_AECNET1 or CONFIG_MODEL_IN_SDCARD in menuconfig",
                 aec_get_mode_string(mode));
        return NULL;
#endif
    default:
        ESP_LOGE(TAG, "Unknown AEC mode: %d", (int)mode);
        return NULL;
    }
#else
    switch (mode) {
    case AEC_MODE_SR_LOW_COST:
    case AEC_MODE_SR_HIGH_PERF:
    case AEC_MODE_VOIP_LOW_COST:
    case AEC_MODE_VOIP_HIGH_PERF:
    case AEC_MODE_FD_LOW_COST:
    case AEC_MODE_FD_HIGH_PERF:
    case AEC_MODE_DR_LOW_COST:
    case AEC_MODE_DR_HIGH_PERF:
    case AEC_MODE_AECNET1:
#if ESP_SR_AEC_LINK_SR_AEC
        return &esp_aec_sr_s32;
#else
        ESP_LOGE(TAG, "%s: SR_AEC engine is not linked, enable CONFIG_SR_AEC_SR in menuconfig",
                 aec_get_mode_string(mode));
        return NULL;
#endif
    default:
        ESP_LOGE(TAG, "Unknown AEC mode: %d", (int)mode);
        return NULL;
    }
#endif
}
