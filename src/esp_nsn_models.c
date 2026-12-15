#include <string.h>
#include "esp_log.h"
#include "esp_nsn_models.h"

/*
 * This file is shipped as source and compiled with the application's sdkconfig.
 * ESP_SR_NSN_LINK_<ENGINE> come from sr_engines.cmake: an engine that is not
 * referenced here is never pulled out of libnsnet*.a, nor are its NN backends.
 */
#if ESP_SR_NSN_LINK_NSNET2
extern const esp_nsn_iface_t esp_nsnet2_quantized;
#endif
#if ESP_SR_NSN_LINK_NSNET3
extern const esp_nsn_iface_t esp_nsnet3;
#endif
#if ESP_SR_NSN_LINK_NSNET4
extern const esp_nsn_iface_t esp_nsnet4;
#endif

static const char *TAG = "esp_nsn_models";

const esp_nsn_iface_t *esp_nsnet_handle_from_name(char *model_name)
{
    if (model_name == NULL) {
        return NULL;
    }

#if ESP_SR_NSN_LINK_NSNET4
    if (strcmp(model_name, "nsnet4") == 0) {
        return &esp_nsnet4;
    }
#endif
#if ESP_SR_NSN_LINK_NSNET3
    if (strcmp(model_name, "nsnet3") == 0) {
        return &esp_nsnet3;
    }
#endif
#if ESP_SR_NSN_LINK_NSNET2
    if (strcmp(model_name, "nsnet2") == 0) {
        return &esp_nsnet2_quantized;
    }
#endif

    static const char *const known_models[] = {"nsnet2", "nsnet3", "nsnet4"};
    for (size_t i = 0; i < sizeof(known_models) / sizeof(known_models[0]); i++) {
        if (strcmp(model_name, known_models[i]) == 0) {
            ESP_LOGE(TAG, "%s: the %s engine is not linked, select %s or CONFIG_MODEL_IN_SDCARD in menuconfig",
                     model_name, model_name, model_name);
            return NULL;
        }
    }

    ESP_LOGE(TAG, "%s: unknown NSNet model", model_name);
    return NULL;
}
