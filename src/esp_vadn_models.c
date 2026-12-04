#include <stdbool.h>
#include <string.h>
#include "esp_log.h"
#include "esp_vadn_models.h"

/*
 * This file is shipped as source and compiled with the application's sdkconfig.
 * ESP_SR_VADN_LINK_<ENGINE> come from sr_engines.cmake: an engine that is not
 * referenced here is never pulled out of libvadnet.a, nor are its NN backends.
 */
#if ESP_SR_VADN_LINK_VADNET1
extern const esp_vadn_iface_t esp_vadnet1_quantized;
#endif

static const char *TAG = "esp_vadn_models";

static bool prefix_is(const char *model_name, size_t len, const char *prefix)
{
    return strlen(prefix) == len && strncmp(model_name, prefix, len) == 0;
}

const esp_vadn_iface_t *esp_vadn_handle_from_name(const char *model_name)
{
    // vadnet model name : "handle name"_"model size"
    const char *sep = model_name ? strchr(model_name, '_') : NULL;
    if (sep == NULL) {
        return NULL;
    }
    size_t len = sep - model_name;

#if ESP_SR_VADN_LINK_VADNET1
    if (prefix_is(model_name, len, "vadnet1")) {
        return &esp_vadnet1_quantized;
    }
#endif

    if (prefix_is(model_name, len, "vadnet1")) {
        ESP_LOGE(TAG, "%s: the vadnet1 engine is not linked, select a vadnet1 model or CONFIG_MODEL_IN_SDCARD in menuconfig",
                 model_name);
        return NULL;
    }

    ESP_LOGE(TAG, "%s: unknown VADNet model", model_name);
    return NULL;
}
