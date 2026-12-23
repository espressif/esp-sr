// Copyright 2015-2026 Espressif Systems (Shanghai) CO LTD
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#ifndef _ESP_FIXBEAM_H_
#define _ESP_FIXBEAM_H_

#include <stddef.h>
#include <stdint.h>

#include "esp_mic_layout.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ESP_FIXBEAM_SAMPLE_RATE_HZ 16000
/* Legacy default and maximum input channel count. Three channels are also
 * supported. */
#define ESP_FIXBEAM_MIC_NUM 4
#define ESP_FIXBEAM_FFT_SIZE 1024
#define ESP_FIXBEAM_HOP_SIZE 512

typedef struct fixbeam_handle_t fixbeam_handle_t;

typedef enum {
    ESP_FIXBEAM_BEAM_0_DEG = 0,
    ESP_FIXBEAM_BEAM_90_DEG = 1,
    ESP_FIXBEAM_BEAM_180_DEG = 2,
    ESP_FIXBEAM_BEAM_270_DEG = 3,
    ESP_FIXBEAM_BEAM_COUNT = 4,
} esp_fixbeam_output_beam_t;

/**
 * @brief Create a three- or four-microphone fixed beamformer.
 *
 * @param mic_coord Coordinates in meters. Entry i must correspond to input
 *                  channel i. The mic_num entries are copied before return.
 * @param mic_num Number of microphones. Supported values are 3 and 4.
 * @param output_beam Initial emitted beam.
 *
 * @return A FixBeam handle, or NULL for invalid arguments or allocation
 *         failure.
 */
fixbeam_handle_t *esp_fixbeam_create(plane_coord_t *mic_coord,
                                     int mic_num,
                                     esp_fixbeam_output_beam_t output_beam);

/**
 * @brief Release a FixBeam instance. Passing NULL is safe.
 */
void esp_fixbeam_destroy(fixbeam_handle_t *handle);

/**
 * @brief Process one planar PCM16 block.
 *
 * mic_data contains mic_num x 512 samples in channel-major order, where
 * mic_num is the value passed to esp_fixbeam_create(). out_data receives 512
 * mono samples. Invalid pointers are ignored and out_data is left unchanged.
 */
void esp_fixbeam_process(fixbeam_handle_t *handle,
                         int16_t *mic_data,
                         int16_t *out_data);

/**
 * @brief Select the emitted fixed beam.
 *
 * Invalid handles and beam values are ignored. Inactive beams retain their
 * last adaptive state and resume adapting when selected again.
 */
void esp_fixbeam_set_output_beam(fixbeam_handle_t *handle,
                                 esp_fixbeam_output_beam_t output_beam);

/**
 * @brief Clear streaming and adaptive state.
 */
void esp_fixbeam_reset(fixbeam_handle_t *handle);

/**
 * @brief Emit the pending 512-sample overlap tail.
 *
 * valid_samples is set to 512 after a successful process call. Repeated
 * flush calls without an intervening process call set it to zero and leave
 * out_data unchanged. Invalid pointers are ignored.
 */
void esp_fixbeam_flush(fixbeam_handle_t *handle,
                       int16_t *out_data,
                       size_t *valid_samples);

#ifdef __cplusplus
}
#endif

#endif /* _ESP_FIXBEAM_H_ */
