#pragma once
#include "esp_aec.h"
#include "esp_aec_models.h"
#include "esp_agc.h"
#include "esp_nsn_models.h"
#include "esp_vad.h"
#include "esp_vadn_models.h"
#include "esp_wn_iface.h"
#include "esp_wn_models.h"
#include "esp_mic_layout.h"
#include "model_path.h"
#include "sdkconfig.h"
#include "stdbool.h"
#include "stdint.h"
#include "stdlib.h"
#ifdef __cplusplus
extern "C" {
#endif

// AFE: Audio Front-End
// SR:  Speech Recognition
// VC:  Voice Communication

// Set AFE_SR mode
typedef enum {
    SR_MODE_LOW_COST = 0,  // Deprecated, please use afe_mode_t, AFE mode: low cost mode
    SR_MODE_HIGH_PERF = 1, // Deprecated, please use afe_mode_t, AFE mode: high performance mode
} afe_sr_mode_t;

// Set AFE mode
typedef enum {
    AFE_MODE_LOW_COST = 0,  // AFE mode: low cost mode
    AFE_MODE_HIGH_PERF = 1, // AFE mode: high performance mode
} afe_mode_t;

// Set AFE type
typedef enum {
    AFE_TYPE_SR = 0, /**< @deprecated Will be removed in V3.1. Use AFE_TYPE_FD instead.
                      * Speech recognition scenarios, excluding nonlinear noise suppression. */
    AFE_TYPE_VC = 1, /**< @deprecated Will be removed in V3.1. Use AFE_TYPE_FD instead.
                      * Voice communication scenarios, 16 kHz input, including nonlinear noise suppression. */
    AFE_TYPE_VC_8K = 2, /**< @deprecated Will be removed in V3.1. Use AFE_TYPE_FD instead.
                         * Voice communication scenarios, 8 kHz input; input data must be 8 kHz. */
    AFE_TYPE_FD = 3,        // Full duplex single or multi-microphone scenarios, including nonlinear noise suppression
    AFE_TYPE_FAR_FIELD = 4, // Multi-microphone far-field scenarios (2 or more microphones), including dereverberation
    AFE_TYPE_MIMO = 5,      // 2-4 microphone MIMO pipeline (BSS + VADNet channel mix). VADNet is required.
                            // Default AEC is DR AEC (AEC_MODE_DR_LOW_COST / AEC_MODE_DR_HIGH_PERF).
} afe_type_t;

typedef enum {
    AFE_MEMORY_ALLOC_MORE_INTERNAL = 1,          // malloc with more internal ram
    AFE_MEMORY_ALLOC_INTERNAL_PSRAM_BALANCE = 2, // malloc with internal ram and psram in balance
    AFE_MEMORY_ALLOC_MORE_PSRAM = 3              // malloc with more psram
} afe_memory_alloc_mode_t;

typedef enum {
    AFE_MN_PEAK_AGC_MODE_1 = -9, // The peak amplitude of fetch audio is -9dB
    AFE_MN_PEAK_AGC_MODE_2 = -6, // The peak amplitude of fetch audio is -6dB
    AFE_MN_PEAK_AGC_MODE_3 = -3, // The peak amplitude of fetcg is -3dB
    AFE_MN_PEAK_NO_AGC = 0,      // There is no agc gain
} afe_mn_peak_agc_mode_t;

typedef struct {
    int total_ch_num;      // total channel num, include microphone channel, playback channel and unknown channel
    int mic_num;           // microphone channel number
    uint8_t *mic_ids;      // microphone channel indices
    int ref_num;           // playback reference channel number
    uint8_t *ref_ids;      // playback reference channel indices
    int sample_rate;       // sample rate of audio
    plane_coord_t *mic_coord; // microphone coordinates in meters, one entry per selected microphone channel
} afe_pcm_config_t;

/**
 * @brief Input channel format paired with microphone array coordinates.
 *
 * Binds input_format (e.g. "MMMMR", "MXMXR", "RMNM", "RXNM") with the physical
 * 3D coordinates of the microphone array.
 *
 * Channel mapping and debugging mask rule:
 * - 'M': active microphone channel (consumes one entry in mic_coord, fed into AFE)
 * - 'X': masked/disabled physical microphone (consumes one entry in mic_coord, skipped by AFE)
 * - 'R': playback reference channel (does not consume an entry in mic_coord)
 * - 'N': unused/non-microphone hardware slot (does not consume an entry in mic_coord)
 * - mic_coord must contain one entry for each physical microphone ('M' and 'X')
 *   in order. For debugging a multi-microphone array (e.g. 4-mic "MMMMR"), any
 *   'M' can be masked to 'X' (e.g. "MXMXR" or "XMMMR"), and AFE will
 *   automatically select the active 'M' channels and write their corresponding
 *   coordinates into afe_pcm_config_t::mic_coord (e.g. mic_coord[0] and
 *   mic_coord[2] for "MXMXR"). Boards with unused slots (e.g. "RMNM" -> "RXNM")
 *   are handled without ambiguity because 'N' never consumes a mic_coord entry.
 */
typedef struct {
    const char *input_format;    // Channel format string ('M': active mic, 'X': masked mic, 'R': playback ref, 'N': unused)
    const plane_coord_t *mic_coord; // Physical microphone coordinates in meters, ordered as ('M' and 'X') slots in input_format
} afe_input_layout_t;

typedef enum {
    AFE_NS_MODE_WEBRTC = 0, // please use model name of NS, SSP: "WEBRTC"
    AFE_NS_MODE_NET = 1,    // please use model name of NSNET
} afe_ns_mode_t;

typedef enum {
    AFE_AGC_MODE_WEBRTC = 0,  // WEBRTC AGC
    AFE_AGC_MODE_WAKENET = 1, // AGC gain is calculated by wakenet model if wakenet is activated
} afe_agc_mode_t;

/**
 * @brief MIMO fetch channel mixer (AFE_TYPE_MIMO only).
 *
 * VAD: sum every BSS channel whose VAD state is speech (hold last active set on all-noise).
 * WW_VAD: on wake-word trigger, mark VAD-speech channels that did not trigger as exclude
 *         (not mixed). An exclude channel clears after interactive_timeout_ms of silence,
 *         or the exclude set is rebuilt on the next wake.
 */
typedef enum {
    AFE_MIXER_MODE_NONE = 0,
    AFE_MIXER_MODE_VAD = 1,
    AFE_MIXER_MODE_WW_VAD = 2,
} afe_mixer_mode_t;

/**
 * @brief Function to get the debug audio data
 *
 * @param data        The debug audio data which don't be modify. It should be copied away as soon as possible that
 * avoid blocking for too long.
 * @param data_size   The number of bytes of data.
 * @returns
 */
typedef void (*afe_debug_hook_callback_t)(const int16_t *data, int data_size);

typedef enum {
    AFE_DEBUG_HOOK_MASE_TASK_IN = 0,  // To get the input data of mase task
    AFE_DEBUG_HOOK_FETCH_TASK_IN = 1, // To get the input data of fetch task
    AFE_DEBUG_HOOK_MAX = 2
} afe_debug_hook_type_t;

typedef struct {
    afe_debug_hook_type_t hook_type;         // debug type of hook
    afe_debug_hook_callback_t hook_callback; // callback function which transfer debug audio data
} afe_debug_hook_t;

#define AFE_MAX_WAKEWORD_NUM 5
#define AFE_MAX_MIC_NUM 4
// The averaged frame energy in dBFS required to report speech, see vad_energy_threshold
#define AFE_VAD_ENERGY_THRESHOLD_DEFAULT (-60.0f)
#define AFE_VAD_ENERGY_THRESHOLD_MIN (-100.0f)

typedef struct {
    /********** AEC(Acoustic Echo Cancellation) **********/
    bool aec_init;         // Whether to init aec
    aec_mode_t aec_mode;   // The mode of aec, AEC_MODE_SR_LOW_COST or AEC_MODE_SR_HIGH_PERF
    int aec_filter_length; // The filter length of aec
    aec_nlp_level_t aec_nlp_level;     // The nlp level of aec, which is used to control the echo suppression level. default: AEC_NLP_LEVEL_AGGR
    int dr_filter_length;  // The filter length of dereverberation, only valid for AEC_MODE_DR_*

    /********** SE(Speech Enhancement, microphone array processing) **********/
    bool se_init; // Whether to init se (DOA is pipeline-fixed: MIMO on, MISO off; not user-configurable)

    /********** NS(Noise Suppression) **********/
    bool ns_init;              // Whether to init ns
    char *ns_model_name;       // Model name of ns
    afe_ns_mode_t afe_ns_mode; // Model mode of ns

    /********** VAD(Voice Activity Detection) **********/
    bool vad_init;          // Whether to init vad
    vad_mode_t vad_mode;    // The value can be: VAD_MODE_0, VAD_MODE_1, VAD_MODE_2, VAD_MODE_3, VAD_MODE_4
    char *vad_model_name;   // The model name of vad, If it is null, WebRTC VAD will be used.
    int vad_min_speech_ms;  // The minimum duration of speech in ms. It should be bigger than 32 ms, default: 128 ms
    int vad_min_noise_ms;   // The minimum duration of noise or silence in ms. It should be bigger than 64 ms, default:
                            // 1000 ms
    int vad_delay_ms;       // The delay of the first speech frame in ms, default: 128 ms
                            // If you find vad cache can not cover all speech, please increase this value.
    bool vad_mute_playback; // If true, the playback will be muted for vad detection. default: false
    bool vad_enable_channel_trigger; // If true, the vad will be used to choose the channel id. default: false
    float vad_energy_threshold; // The minimum averaged frame energy in dBFS required to report speech. Speech is only
                                // reported when the energy of the last vad_min_speech_ms reaches this threshold and the
                                // vad model triggers as well. A higher value suppresses more low level noise, but quiet
                                // speech may be missed. It is only applied when a vad model is used. After afe is
                                // created, use set_vad_energy_threshold to change it at runtime.

    /********** WakeNet(Wake Word Engine) **********/
    bool wakenet_init;
    char *wakenet_model_name;   // The model name of wakenet 1
    char *wakenet_model_name_2; // The model name of wakenet 2 if has wakenet 2
    det_mode_t wakenet_mode;    // The mode of wakenet
    int interactive_timeout_ms; // Silence timeout in ms on the woken channel before exiting interactive state (default: 10000 ms)
                                // Also used by AFE_MIXER_MODE_WW_VAD as exclude-channel silence timeout.


    /********** AGC(Automatic Gain Control) **********/
    bool agc_init; // Whether to init agc
    afe_agc_mode_t
        agc_mode; // The AGC mode for ASR. and the gain generated by AGC acts on the audio after far linear gain.
    int agc_compression_gain_db; // Compression gain in dB (default 9)
    int agc_target_level_dbfs;   // Target level in -dBfs of envelope (default 3, means target level is -3 dBFS)

    /********** General AFE(Audio Front End) parameter **********/
    afe_pcm_config_t pcm_config; // Config the channel num of original data which is fed to the afe feed function.
    afe_mode_t afe_mode;         // The mode of afe， AFE_MODE_LOW_COST or AFE_MODE_HIGH_PERF
    afe_type_t afe_type;         // The mode of afe， AFE_MODE_LOW_COST or AFE_MODE_HIGH_PERF
    int afe_perferred_core;      // The preferred core of afe se task, which is created in afe_create function.
    int afe_perferred_priority;  // The preferred priority of afe se task, which is created in afe_create function.
    int afe_ringbuf_size;        // The ring buffer size: the number of frame data in ring buffer.
    afe_memory_alloc_mode_t memory_alloc_mode; // The memory alloc mode for afe. From Internal RAM or PSRAM
    float afe_linear_gain; // The linear gain for afe output the value should be in [0.1, 10.0]. This value acts
                           // directly on the output amplitude: out_linear_gain * amplitude.
    bool debug_init;
    bool fixed_first_channel; // If true, the channel after first wake-up is fixed to raw data of microphone
                              // otherwise, select channel number by wakenet
    bool fixed_output_channel; // If true, the output channel is fixed to the microphone channel, otherwise, select channel number by wakenet or vad
    bool output_playback_channel; // If true, the playback reference channel will be outputted in afe fetch function
    char **wakenet_extra_models; // Additional WakeNet model names (slot 2 .. N-1), memory managed by afe_config_*
    int wakenet_extra_model_num; // Number of entries in wakenet_extra_models (default: 0)
    afe_mixer_mode_t mixer; // MIMO mixer; MIMO+WakeNet defaults to WW_VAD,
    // falls back to VAD when WakeNet is not enabled
} afe_config_t;

/**
 * @brief Get AFE default configuration. The default configuration will enable all algorithms as much as possible based
 * on the chip target and input format. You can manually fine-tune it after creating the configuration
 *
 * The input format:
 * M to represent an active microphone channel
 * X to represent a masked/disabled physical microphone channel
 * R to represent a playback reference channel
 * N to represent an unknown or unused channel
 *
 * For example, input_format="MMNR" indicates that the input data consists of four channels,
 * which are the microphone channel, the microphone channel, an unused channel, and the playback channel
 *
 * @param input_format     The input format
 * @param models           Models from partition, which is configured by Kconfig
 * @param type             The type of afe. Prefer AFE_TYPE_FD or AFE_TYPE_FAR_FIELD.
 *                         AFE_TYPE_MIMO selects the 2-4 mic MIMO pipeline and requires a VADNet model.
 *                         AFE_TYPE_SR / AFE_TYPE_VC / AFE_TYPE_VC_8K will be removed in V3.1
 * @param mode             The mode of afe, AFE_MODE_LOW_COST or AFE_MODE_HIGH_PERF
 *
 * Microphone coordinates are not an argument (pcm_config.mic_coord is NULL).
 * Use afe_config_init_with_layout() or afe_set_input_layout() to configure
 * microphone array coordinates, especially when the array has 3 or more microphones.
 *
 * @return afe_config_t*  The default config of afe, or NULL if input_format has no valid microphone channel
 */
afe_config_t *afe_config_init(const char *input_format, srmodel_list_t *models, afe_type_t type, afe_mode_t mode);

/**
 * @brief Get AFE default configuration from an input layout (input_format + mic_coord).
 *
 * Validates layout (with physical microphones 'M' and 'X' ordered as
 * layout->mic_coord[0 .. phys_mic_num - 1]), writes the selected 'M' channel indices
 * and their corresponding coordinates into afe_config->pcm_config.
 * DOA is enabled by the selected pipeline (e.g. AFE_TYPE_MIMO), not by a config flag.
 * Logs an error and returns NULL if there is no valid microphone or coordinate data.
 *
 * @param layout   Input channel format and microphone coordinates. Any 'M' may be
 *                 masked to 'X' for debugging (e.g. "MXMXR" for a 4-mic board, or
 *                 "RXNM" for a 2-mic board with an unused slot 'N').
 *                 Both input_format and mic_coord must contain valid data.
 * @param models   Models from partition, which is configured by Kconfig
 * @param type     The type of afe. Prefer AFE_TYPE_FD or AFE_TYPE_FAR_FIELD.
 *                 AFE_TYPE_MIMO selects the 2-4 mic MIMO pipeline and requires a VADNet model.
 *                 AFE_TYPE_SR / AFE_TYPE_VC / AFE_TYPE_VC_8K will be removed in V3.1
 * @param mode     The mode of afe, AFE_MODE_LOW_COST or AFE_MODE_HIGH_PERF
 *
 * @return afe_config_t*  The default config of afe, or NULL if layout has no valid data
 */
afe_config_t *afe_config_init_with_layout(const afe_input_layout_t *layout,
                                          srmodel_list_t *models,
                                          afe_type_t type,
                                          afe_mode_t mode);

/**
 * @brief Set input channel format and microphone array coordinates on an existing AFE config.
 *
 * Validates layout ('M' and 'X' physical microphone slots mapped in order to
 * layout->mic_coord), writes the selected 'M' microphone channels and their corresponding
 * coordinates into afe_config->pcm_config (deep-copied), and runs afe_config_check().
 * Caller's layout and mic_coord buffers do not need to remain valid after return.
 * Logs an error and returns NULL if there is no valid microphone or coordinate data.
 *
 * @param afe_config  AFE config from afe_config_init() or afe_config_alloc()
 * @param layout      Input layout containing valid input_format and mic_coord
 *
 * @return afe_config on success, or NULL on NULL arguments or invalid layout data
 */
afe_config_t *afe_set_input_layout(afe_config_t *afe_config, const afe_input_layout_t *layout);

/**
 * @brief Check AFE configuration and make sure it is correct.
 *
 * @warning If there is a configuration conflict, this function will modify some parameters.
 * The guiding behind these modifications is to maintain the highest performance of the output audio and results.
 * And remove the conflict between different algorithms.
 *
 * For example, If input is two-channel data, the SE(BSS) algorithm will be prioritized over the NS algorithm.
 * If SE(BSS) algorithm is deactivated, will only use the first microphone channel.
 *
 * @param afe_config       Input AFE config
 *
 * @return afe_config_t*  The modified AFE config
 */
afe_config_t *afe_config_check(afe_config_t *afe_config);

/**
 * @brief Parse input format
 *
 * @param input_format The input format, same with afe_config_init() function
 * @param pcm_config   The pcm config
 *
 * @return true if the input format is parsed successfully, otherwise false
 */
bool afe_parse_input_format(const char *input_format, afe_pcm_config_t *pcm_config);

/**
 * @brief Parse input layout (input_format + microphone array coordinates)
 *
 * Validates layout (physical microphones 'M' and 'X' mapped in order to
 * layout->mic_coord), and populates pcm_config with the selected active 'M'
 * microphone/reference channel indices and corresponding microphone coordinates.
 *
 * @param layout       Input layout containing valid input_format and mic_coord
 * @param pcm_config   Output pcm config (caller frees mic_ids, ref_ids, and mic_coord)
 *
 * @return true if the layout is parsed successfully, otherwise false (with error logged)
 */
bool afe_parse_input_layout(const afe_input_layout_t *layout, afe_pcm_config_t *pcm_config);

/**
 * @brief Parse I2S input data
 *
 * @param data         The input multi channel data
 * @param frame_size   The frame size of input, it is also the size of single channel data
 * @param mic_data     The output microphone data
 * @param ref_data     The output playback reference data
 * @param pcm_config   The pcm config
 *
 */
void afe_parse_input(int16_t *data, int frame_size, int16_t *mic_data, int16_t *ref_data, afe_pcm_config_t *pcm_config);

/**
 * @brief Parse input data, from interleaved arrangement to contiguous arrangement
 *
 * @param data         The input multi channel data
 * @param frame_size   The frame size of input, it is also the size of single channel data
 * @param channel_num  The channel number of data
 * @param out_data     The output data
 *
 */
void afe_parse_data(int16_t *data, int frame_size, int channel_num, int16_t *out_data);

/**
 * @brief Format input data, from contiguous arrangement to interleaved arrangement
 *
 * @param data         The input multi channel data
 * @param frame_size   The frame size of input, it is also the size of single channel data
 * @param channel_num  The channel number of data
 * @param out_data     The output data
 *
 */
void afe_format_data(int16_t *data, int frame_size, int channel_num, int16_t *out_data);

/**
 * @brief Adjust the gain of input data
 *
 * @warning the input data will be modified inplace.
 *
 * @param data         The input audio data
 * @param frame_size   The frame size of input, it is also the size of single channel data
 * @param factor       The gain factor
 *
 * @return int16_t*    The output audio data
 */
int16_t *afe_adjust_gain(int16_t *data, int frame_size, float factor);

/**
 * @brief Adjust the gain of input data
 *
 * @warning the input data will be modified inplace.
 *
 * @param in_data         The input audio data
 * @param in_frame_size   Input data frame size of input
 * @param channel_num     The channel number of input data, which is same as output data
 * @param out_data        The output audio data
 * @param out_frame_size  Onput data frame size of input
 *
 */
void afe_concat_data(int16_t *in_data, int in_frame_size, int channel_num, int16_t *out_data, int out_frame_size);

/**
 * @brief Copy the afe config
 *
 * @param dst_config    The destination afe config
 * @param src_config    The source afe config
 *
 * @return   The destination afe config
 */
afe_config_t *afe_config_copy(afe_config_t *dst_config, const afe_config_t *src_config);

/**
 * @brief Print the afe config
 *
 * @param afe_config    The afe config
 */
void afe_config_print(const afe_config_t *afe_config);

/**
 * @brief Allocate afe config
 *
 * @return The afe config pointer
 */
afe_config_t *afe_config_alloc();

/**
 * @brief Free afe config
 *
 * @param afe_config  The afe config pointer
 */
void afe_config_free(afe_config_t *afe_config);

#ifdef __cplusplus
}
#endif
