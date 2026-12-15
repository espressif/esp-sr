// Copyright 2015-2026 Espressif Systems (Shanghai) PTE LTD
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
#ifndef _ESP_AEC_H_
#define _ESP_AEC_H_

#include <stdbool.h>
#include <stdint.h>
#include "esp_aec_nlp.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    AEC_MODE_SR_LOW_COST = 0,     // Low Cost AEC for speech recognition
    AEC_MODE_SR_HIGH_PERF = 1,    // High Performance AEC for speech recognition
    AEC_MODE_VOIP_LOW_COST = 3,   // Low Cost AEC for voice communication
    AEC_MODE_VOIP_HIGH_PERF = 4,  // High Performance AEC for voice communication
    AEC_MODE_FD_LOW_COST = 5,     // Low Cost AEC for full duplex
    AEC_MODE_FD_HIGH_PERF = 6,    // High Performance AEC for full duplex
    AEC_MODE_DR_LOW_COST = 7,     // multi-microphone DR+AEC low cost mode
    AEC_MODE_DR_HIGH_PERF = 8,    // multi-microphone DR+AEC high performance mode
    AEC_MODE_AECNET1 = 9,         // DRAEC linear frontend + neural mask network
} aec_mode_t;

/**
 * @brief Dereverberation (DR) operating mode for DRAEC.
 */
typedef enum {
    AEC_DR_MODE_ENABLED = 0,  /**< Default: Joint dereverberation and echo cancellation enabled. */
    AEC_DR_MODE_DR_ONLY = 1,  /**< Dereverberation only (echo cancellation disabled). */
    AEC_DR_MODE_AEC_ONLY = 2, /**< Echo cancellation only (dereverberation disabled). */
} aec_dr_mode_t;

/**
 * @brief Configuration structure for the ESP Acoustic Echo Canceller (AEC).
 */
typedef struct {
    int mic_num;               /**< Number of microphones used for input. */
    int ref_num;               /**< Number of reference signals (e.g., playback signals). */
    int out_num;               /**< Number of output channels. */
    int filter_length;         /**< Length of the echo cancellation filter. */
    int sample_rate;           /**< Sampling rate of the audio signals in Hz. */
    uint32_t caps;             /**< Bitwise OR of MALLOC_CAP_* flags indicating the type of memory to be returned. */
    aec_mode_t mode;           /**< Operating mode of the AEC (e.g., SR, FD, VOIP, RLS/DRAEC). */
    aec_nlp_level_t nlp_level; /**< Non-Linear Processing (NLP) level for echo suppression. */
    int dr_filter_length;      /**< Dereverberation filter length for DRAEC (0 defaults to filter_length). */
    int dr_delay;              /**< Dereverberation prediction delay in frames for DRAEC (0 defaults to 2). */
    aec_dr_mode_t dr_mode;     /**< Dereverberation mode for DRAEC (defaults to AEC_DR_MODE_ENABLED). */
} aec_config_t;

typedef struct aec_handle aec_handle_t;

/**
 * @brief Creates an instance to the AEC structure.
 * Please get frame size by aec_get_chunksize() function
 *
 * @param sample_rate       The Sampling frequency (Hz) must be 16000.
 * @param filter_length     Number of filter, recommend to set 4. The larger the filter_length, the more resource consumption.
 * @param channel_num       The input microphone channel number
 * @param mode              The mode of AEC, recommend to set AEC_MODE_SR_LOW_COST
 * @return
 *         - NULL: Create failed
 *         - Others: The instance of AEC
 */
aec_handle_t *aec_create(int sample_rate, int filter_length, int channel_num, aec_mode_t mode);

/**
 * @brief Create an Acoustic Echo Canceller (AEC) instance with the specified configuration.
 *
 * @param config Pointer to an aec_config_t structure containing the configuration
 *               parameters for the AEC instance.
 * @return Pointer to the created aec_handle_t instance on success, or NULL on failure.
 */
aec_handle_t *aec_create_from_config(aec_config_t *config);

/**
 * @brief Performs echo cancellation a frame, based on the audio sent to the speaker and frame from mic.
 *
 * Full-duplex modes apply NLP in this call. Multi-channel data is planar: "ch0 ch0 ch0 ..., ch1 ch1 ch1 ...".
 * indata, refdata and outdata are 16-bit signed. Allocate them with heap_caps_aligned_alloc().
 */
void aec_process(const aec_handle_t *handle, int16_t *indata, int16_t *refdata, int16_t *outdata);

/**
 * @brief Performs linear echo cancellation for one frame, without NLP.
 *
 * Call aec_nlp_process() afterwards when residual-echo suppression is required.
 */
void aec_linear_process(const aec_handle_t *handle, int16_t *indata, int16_t *refdata, int16_t *outdata);

/**
 * @brief Echo cancellation with 16-bit PCM input and float32 output normalized to [-1, 1].
 *
 * Full-duplex modes include NLP. Output layout matches aec_process().
 */
void aec_process_f32(const aec_handle_t *handle, int16_t *indata, int16_t *refdata, float *outdata);

/**
 * @brief Linear echo cancellation with 16-bit PCM input and float32 output normalized to [-1, 1].
 */
void aec_linear_process_f32(const aec_handle_t *handle, int16_t *indata, int16_t *refdata, float *outdata);

/**
 * @brief Nonlinear residual-echo suppression. Call immediately after aec_linear_process().
 * @return Number of output samples, or 0 when this mode has no NLP stage.
 */
int aec_nlp_process(const aec_handle_t *handle, int16_t *outdata);

/**
 * @brief Nonlinear residual-echo suppression for the first output channel only.
 *
 * Call immediately after aec_linear_process(). Writes one planar channel into
 * outdata (frame_size samples). Multi-mic DRAEC/AECNET1 use this for a MISO
 * NLP bypass channel without running NLP on every microphone.
 *
 * @return Number of output samples (== frame_size), or 0 when unavailable.
 */
int aec_nlp_process_first_channel(const aec_handle_t *handle, int16_t *outdata);

/** Set the NLP level. Returns the level applied. Full-duplex modes only. */
aec_nlp_level_t aec_set_nlp_level(const aec_handle_t *handle, aec_nlp_level_t level);

/**
 * @brief Set the dereverberation mode at runtime. DRAEC modes only.
 * @return 0 on success, -1 if unsupported or invalid.
 */
int aec_set_dr_mode(const aec_handle_t *handle, aec_dr_mode_t dr_mode);

/** Samples per frame for one channel. */
int aec_get_chunksize(const aec_handle_t *handle);

char *aec_get_mode_string(aec_mode_t aec_mode);
char *aec_get_nlp_string(aec_nlp_level_t nlp_level);
char *aec_get_config_string(const aec_handle_t *handle);
void aec_print_config(const aec_handle_t *handle);
void aec_destroy(aec_handle_t *handle);

#ifdef __cplusplus
}
#endif

#endif // _ESP_AEC_H_
