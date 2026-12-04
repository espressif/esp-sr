#pragma once

#include "esp_afe_sr_iface.h"

#ifdef __cplusplus
extern "C" {
#endif

extern const esp_afe_sr_iface_t esp_afe_sr_1mic;
extern const esp_afe_sr_iface_t esp_afe_sr_2mic;
extern const esp_afe_sr_iface_t esp_afe_sr_ma_rec;
extern const esp_afe_sr_iface_t esp_afe_sr_ma_track;

/**
 * @brief Select an AFE SR pipeline interface (`esp_afe_sr_iface_t`) from `afe_config_t`.
 *
 * Matches `(config->afe_type, config->afe_mode, config->pcm_config.mic_num)`:
 * - `mic_num == 1` or `AFE_TYPE_VC` / `AFE_TYPE_VC_8K` / `AFE_TYPE_FD` -> `&esp_afe_sr_1mic`
 * - `AFE_TYPE_TRACK` (Microphone Array Real-Time Tracking)             -> `&esp_afe_sr_ma_track`
 * - `AFE_TYPE_REC`   (Microphone Array Recording / Dual-Talk Merging)  -> `&esp_afe_sr_ma_rec`
 * - `mic_num` 2..4  (with `AFE_TYPE_SR`)                              -> `&esp_afe_sr_2mic`
 * - `mic_num > 4`    (with `AFE_TYPE_SR`)                              -> `&esp_afe_sr_ma_rec`
 */
const esp_afe_sr_iface_t *esp_afe_handle_from_config(const afe_config_t *config);

#ifdef __cplusplus
}
#endif
