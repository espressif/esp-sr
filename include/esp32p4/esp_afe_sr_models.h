#pragma once

#include "esp_afe_sr_iface.h"

#ifdef __cplusplus
extern "C" {
#endif

extern const esp_afe_sr_iface_t esp_afe_sr_1mic;
extern const esp_afe_sr_iface_t esp_afe_sr_2mic;
extern const esp_afe_sr_iface_t esp_afe_sr_mimo;
extern const esp_afe_sr_iface_t esp_afe_sr_ma_rec;
extern const esp_afe_sr_iface_t esp_afe_sr_ma_track;

/**
 * @brief Select an AFE SR pipeline interface (`esp_afe_sr_iface_t`) from `afe_config_t`.
 *
 * - `AFE_TYPE_MIMO` -> `&esp_afe_sr_mimo` (2-4 mics; create fails unless VADNet is selected)
 * - `mic_num == 1`  -> `&esp_afe_sr_1mic`
 * - otherwise       -> `&esp_afe_sr_2mic`
 */
const esp_afe_sr_iface_t *esp_afe_handle_from_config(const afe_config_t *config);

#ifdef __cplusplus
}
#endif
