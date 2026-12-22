#pragma once

#include "esp_aec_iface.h"

#define ESP_AECN_PREFIX "aecnet"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Get the AEC backend handle from mode
 *
 * @param mode   The AEC operating mode
 * @returns The handle of AEC backend, or NULL if unsupported / not linked
 */
const esp_aec_iface_t *esp_aec_handle_from_mode(aec_mode_t mode);

#ifdef __cplusplus
}
#endif
