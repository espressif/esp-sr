#include <stdbool.h>
#include <string.h>
#include "esp_log.h"
#include "esp_wn_models.h"

/*
 * This file is shipped as source and compiled with the application's sdkconfig.
 * ESP_SR_WN_LINK_<ENGINE> come from sr_engines.cmake: an engine that is not
 * referenced here is never pulled out of libwakenet.a, nor are its NN backends.
 */
#if ESP_SR_WN_LINK_WN9
extern const esp_wn_iface_t esp_sr_wakenet9_quantized;
#endif
#if ESP_SR_WN_LINK_WN9S
extern const esp_wn_iface_t esp_sr_wakenet9s_quantized;
#endif
#if ESP_SR_WN_LINK_WN9L
extern const esp_wn_iface_t esp_sr_wakenet9l_quantized;
#endif
#if ESP_SR_WN_LINK_WN10
extern const esp_wn_iface_t esp_sr_wakenet10_quantized;
#endif

static const char *TAG = "esp_sr_models";

static bool prefix_is(const char *model_name, size_t len, const char *prefix)
{
    return strlen(prefix) == len && strncmp(model_name, prefix, len) == 0;
}

const esp_wn_iface_t *esp_wn_handle_from_name(const char *model_name)
{
    // wakenet model name : "handle name"_"wake word"
    const char *sep = model_name ? strchr(model_name, '_') : NULL;
    if (sep == NULL) {
        return NULL;
    }
    size_t len = sep - model_name;

#if ESP_SR_WN_LINK_WN10
    if (prefix_is(model_name, len, "wn10") || prefix_is(model_name, len, "wn10l") || prefix_is(model_name, len, "wn10s")) {
        return &esp_sr_wakenet10_quantized;
    }
#endif
#if ESP_SR_WN_LINK_WN9
    if (prefix_is(model_name, len, "wn9")) {
        return &esp_sr_wakenet9_quantized;
    }
#endif
#if ESP_SR_WN_LINK_WN9S
    if (prefix_is(model_name, len, "wn9s")) {
        return &esp_sr_wakenet9s_quantized;
    }
#endif
#if ESP_SR_WN_LINK_WN9L
    if (prefix_is(model_name, len, "wn9l")) {
        return &esp_sr_wakenet9l_quantized;
    }
#endif

    static const char *const known_prefixes[] = {"wn9", "wn9s", "wn9l", "wn10", "wn10l", "wn10s"};
    for (size_t i = 0; i < sizeof(known_prefixes) / sizeof(known_prefixes[0]); i++) {
        if (prefix_is(model_name, len, known_prefixes[i])) {
            ESP_LOGE(TAG, "%s: the %.*s engine is not linked, select a %.*s wake word or CONFIG_MODEL_IN_SDCARD in menuconfig",
                     model_name, (int)len, model_name, (int)len, model_name);
            return NULL;
        }
    }

    ESP_LOGE(TAG, "%s: unknown WakeNet model", model_name);
    return NULL;
}

char *esp_wn_wakeword_from_name(const char *model_name)
{
    return (char *)model_name;
}
