#pragma once

#include "dl_lib_convq_queue.h"
#include "esp_afe_config.h"
#include "esp_afe_sr_iface.h"
#include "esp_nsn_iface.h"
#include "esp_vadn_iface.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "sr_ringbuf.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    AFE_SE_NONE = 0,
    AFE_SE_BSS_HPS16FFT, // int16 FFT BSS, 2 microphones only
    AFE_SE_BSS_DLFFT,    // float32 AuxIVA, 2 to 4 microphones
    AFE_SE_BSS_728,      // ESP32-S3 BSS, 2 microphones only
} afe_se_type_t;

typedef struct {
    uint64_t total_us;
    uint64_t max_us;
    uint32_t count;
    uint64_t cum_total_us;
    uint64_t cum_max_us;
    uint32_t cum_count;
} afe_time_stats_t;

typedef struct {
    size_t internal_bytes;
    size_t psram_bytes;
} afe_mem_stats_t;

/**
 * @brief Unified AFE SR instance state shared across all pipelines.
 *
 * Each pipeline file (`esp_afe_sr_1mic.c`, `esp_afe_sr_2mic.c`, `esp_afe_sr_mimo.c`, `esp_afe_sr_ma_rec.c`,
 * `esp_afe_sr_ma_track.c`, etc.) can freely compose stage primitives in its own registered `create`, `feed`, and
 * `fetch_with_delay` functions, and attach custom algorithm state via `pipeline_priv`,
 * `priv_format_pipeline`, and `priv_destroy`.
 */
struct esp_afe_sr_data_t {
    const char *version;
    bool is_1mic;
    bool enable_time_stats;

    // Optional hooks for pipeline-specific state (e.g., DR+AEC, OnlineWPE, custom beamformers)
    void *pipeline_priv;
    void (*priv_format_pipeline)(esp_afe_sr_data_t *afe, char *buf, size_t buf_len);
    void (*priv_destroy)(esp_afe_sr_data_t *afe);

    // AEC / Dereverberation
    bool enable_aec;
    void *aec_handle;
    int aec_frame_size;
    int aec_filter_length;
    int16_t *aec_ref;
    int16_t *aec_out;

    // VAD
    bool enable_vad;
    bool enable_vad_trigger;
    void *vad_handle;
    int vad_frame_size;
    int vad_cache_max_bytes;
    int vad_cache_bytes;
    bool vad_mute_playback;
    const esp_vadn_iface_t *vadnet;
    model_iface_data_t *vadnet_model_data;

    // WakeNet
    bool enable_wn;
    int wakenet_num; // Number of active wakenet models
    const esp_wn_iface_t *wakenet[AFE_MAX_WAKEWORD_NUM];
    model_iface_data_t *model_data[AFE_MAX_WAKEWORD_NUM];
    char *wakenet_model_names[AFE_MAX_WAKEWORD_NUM];
    int wn_frame_size;
    det_mode_t wn_mode;

    // SE (BSS)
    bool enable_se;
    bool enable_doa; // true when BSS DOA is enabled (pipeline-selected, e.g. MIMO)
    afe_se_type_t se_type;
    void *se_handle;
    int se_frame_size;

    // NS
    bool enable_ns;
    int ns_frame_size;
    const esp_nsn_iface_t *nsnet;
    esp_nsn_data_t *nsnet_model_data;

    // WebRTC NS and AGC
    bool enable_agc;
    int agc_frame_size;
    void *webrtc_handle;
    int webrtc_frame_size;

    // AFE General Setting & Buffers
    afe_config_t *config;
    sr_ringbuf_handle_t afe_rb;
    sr_ringbuf_handle_t mase_rb;
    int feed_frame_size;
    int fetch_frame_size;
    int fetch_frame_bytes;
    int fetch_nch;
    int feed_nch;
    float fetch_gain;
    float vad_energy;
    int8_t first_wake_time;
    int wn_last_trigger_channel; // -1 until the first wake word
    int wn_trigger_switch_count;
    int16_t *feed_in;
    int16_t *feed_out;
    int16_t *fetch_in;
    int16_t *fetch_out;
    bool feed_task_flag;
    bool fetch_task_flag;
    SemaphoreHandle_t feed_lock;
    SemaphoreHandle_t fetch_lock;
    dl_convq_queue_t *mfcc_cq; // used to share mfcc data between vadnet and wakenet
    afe_fetch_result_t *fetch_result;

    // Optional profiling stats
    afe_time_stats_t feed_time_stats;
    afe_time_stats_t fetch_time_stats;
    afe_time_stats_t aec_time_stats;
    afe_time_stats_t bss_time_stats;
    afe_time_stats_t vad_time_stats;
    afe_time_stats_t wakenet_time_stats;
    afe_mem_stats_t total_mem_stats;
    afe_mem_stats_t aec_mem_stats;
    afe_mem_stats_t bss_mem_stats;
    afe_mem_stats_t vad_mem_stats;
    afe_mem_stats_t wn_mem_stats;
    afe_mem_stats_t buf_mem_stats;
};

/* ============================================================================
 * 1. Composable Init Building Blocks (for pipeline `create_from_config`)
 * ============================================================================ */

#define AFE_SE_BSS_DEFAULT_FRAME_MS 64

esp_afe_sr_data_t *afe_sr_core_alloc(const afe_config_t *afe_config,
                                     const char *version,
                                     bool is_1mic,
                                     uint32_t *out_caps);
#ifdef __cplusplus
void afe_sr_init_se_bss(esp_afe_sr_data_t *afe, int se_frame_ms = AFE_SE_BSS_DEFAULT_FRAME_MS, bool enable_doa = false);
#else
void afe_sr_init_se_bss(esp_afe_sr_data_t *afe, int se_frame_ms, bool enable_doa);
#endif
void afe_sr_init_aec(esp_afe_sr_data_t *afe, uint32_t caps);
void afe_sr_init_ns_agc(esp_afe_sr_data_t *afe);
void afe_sr_init_buffers(esp_afe_sr_data_t *afe, uint32_t caps);
void afe_sr_init_vad(esp_afe_sr_data_t *afe);
void afe_sr_init_wn(esp_afe_sr_data_t *afe);

void afe_sr_aec_format_pipeline(esp_afe_sr_data_t *afe, char *buf, size_t buf_len);
void afe_sr_aec_destroy(esp_afe_sr_data_t *afe);

/* ============================================================================
 * 2. Composable Feed Stage Building Blocks (for pipeline `feed`)
 * ============================================================================ */

bool afe_sr_feed_enter(esp_afe_sr_data_t *afe, const int16_t *in);
void afe_sr_feed_exit(esp_afe_sr_data_t *afe);

void afe_sr_stage_aec(esp_afe_sr_data_t *afe,
                      const int16_t *in,
                      int16_t **out_pcm,
                      int16_t **out_scratch);
void afe_sr_stage_parse_bypass(esp_afe_sr_data_t *afe,
                               const int16_t *in,
                               int16_t **out_pcm,
                               int16_t **out_scratch);
void afe_sr_stage_se_bss(esp_afe_sr_data_t *afe,
                         int16_t *in_pcm,
                         int16_t *scratch_pcm,
                         int16_t **out_pcm,
                         int16_t **out_scratch);
void afe_sr_stage_nsnet(esp_afe_sr_data_t *afe,
                        int16_t *in_pcm,
                        int16_t *scratch_pcm,
                        int16_t **out_pcm,
                        int16_t **out_scratch);
int afe_sr_stage_rb_write_1mic(esp_afe_sr_data_t *afe, int16_t *in_pcm);
/** Write planar PCM; RB atom = fetch_frame planar block (split feed when feed > fetch). */
int afe_sr_stage_rb_write_multimic(esp_afe_sr_data_t *afe, int16_t *in_pcm, int16_t *scratch_pcm);

/* ============================================================================
 * 3. Composable Fetch Stage Building Blocks (for pipeline `fetch_with_delay`)
 * ============================================================================ */

bool afe_sr_fetch_enter(esp_afe_sr_data_t *afe);
void afe_sr_fetch_exit(esp_afe_sr_data_t *afe);

/** Read one planar fetch atom into fetch_in (no interleave/de-interleave). */
bool afe_sr_stage_rb_read(esp_afe_sr_data_t *afe, TickType_t ticks_to_wait);
vad_state_t afe_sr_stage_vad_run(esp_afe_sr_data_t *afe);
wakenet_state_t afe_sr_stage_wn_run_1mic(esp_afe_sr_data_t *afe);
wakenet_state_t afe_sr_stage_wn_run_multimic(esp_afe_sr_data_t *afe);
float afe_sr_stage_vad_energy(esp_afe_sr_data_t *afe);
void afe_sr_stage_fetch_out(esp_afe_sr_data_t *afe, vad_state_t res_vad);

void afe_sr_update_time_stats(afe_time_stats_t *stats,
                              const char *name,
                              uint64_t elapsed_us,
                              int frame_size,
                              int sample_rate);

/* ============================================================================
 * 4. Shared Runtime Control, Query & Lifecycle Functions
 * ============================================================================ */

int afe_sr_core_reset_buffer(esp_afe_sr_data_t *afe);
int afe_sr_core_get_feed_chunksz(esp_afe_sr_data_t *afe);
int afe_sr_core_get_fetch_chunksz(esp_afe_sr_data_t *afe);
int afe_sr_core_get_feed_channel_num(esp_afe_sr_data_t *afe);
int afe_sr_core_get_fetch_channel_num(esp_afe_sr_data_t *afe);
int afe_sr_core_get_sample_rate(esp_afe_sr_data_t *afe);
int afe_sr_core_set_wakenet_threshold(esp_afe_sr_data_t *afe, int index, float threshold);
int afe_sr_core_reset_wakenet_threshold(esp_afe_sr_data_t *afe, int index);
int afe_sr_core_set_vadnet_threshold(esp_afe_sr_data_t *afe, float threshold);
float afe_sr_core_get_vadnet_threshold(esp_afe_sr_data_t *afe);
int afe_sr_core_set_vad_energy_threshold(esp_afe_sr_data_t *afe, float threshold);
float afe_sr_core_get_vad_energy_threshold(esp_afe_sr_data_t *afe);
int afe_sr_core_disable_wakenet(esp_afe_sr_data_t *afe);
int afe_sr_core_enable_wakenet(esp_afe_sr_data_t *afe);
int afe_sr_core_disable_aec(esp_afe_sr_data_t *afe);
int afe_sr_core_enable_aec(esp_afe_sr_data_t *afe);
int afe_sr_core_disable_se(esp_afe_sr_data_t *afe);
int afe_sr_core_enable_se(esp_afe_sr_data_t *afe);
int afe_sr_core_disable_ns(esp_afe_sr_data_t *afe);
int afe_sr_core_enable_ns(esp_afe_sr_data_t *afe);
int afe_sr_core_disable_agc(esp_afe_sr_data_t *afe);
int afe_sr_core_enable_agc(esp_afe_sr_data_t *afe);
int afe_sr_core_disable_vad(esp_afe_sr_data_t *afe);
int afe_sr_core_enable_vad(esp_afe_sr_data_t *afe);
int afe_sr_core_reset_vad(esp_afe_sr_data_t *afe);
int afe_sr_core_add_wakenet_model(esp_afe_sr_data_t *afe, const char *model_name);
afe_channel_t *afe_sr_core_get_doa_info(esp_afe_sr_data_t *afe);
void afe_sr_core_print_pipeline(esp_afe_sr_data_t *afe);
void afe_sr_core_destroy(esp_afe_sr_data_t *afe);

/**
 * @brief Macro to define a complete `esp_afe_sr_iface_t` vtable.
 *        Each pipeline registers its own `create_fn`, `feed_fn`, and `fetch_with_delay_fn`.
 */
#define ESP_AFE_SR_DEFINE_IFACE(iface_sym, create_fn, feed_fn, fetch_with_delay_fn) \
    static afe_fetch_result_t *iface_sym##_fetch_default(esp_afe_sr_data_t *afe)    \
    {                                                                               \
        return (fetch_with_delay_fn)(afe, 2000 / portTICK_PERIOD_MS);               \
    }                                                                               \
    const esp_afe_sr_iface_t iface_sym = {                                          \
        .create_from_config       = (create_fn),                                    \
        .feed                     = (feed_fn),                                      \
        .fetch                    = iface_sym##_fetch_default,                      \
        .fetch_with_delay         = (fetch_with_delay_fn),                          \
        .reset_buffer             = afe_sr_core_reset_buffer,                       \
        .get_feed_chunksize       = afe_sr_core_get_feed_chunksz,                   \
        .get_fetch_chunksize      = afe_sr_core_get_fetch_chunksz,                  \
        .get_samp_rate            = afe_sr_core_get_sample_rate,                    \
        .get_channel_num          = afe_sr_core_get_feed_channel_num,               \
        .get_feed_channel_num     = afe_sr_core_get_feed_channel_num,               \
        .get_fetch_channel_num    = afe_sr_core_get_fetch_channel_num,              \
        .set_wakenet_threshold    = afe_sr_core_set_wakenet_threshold,              \
        .reset_wakenet_threshold  = afe_sr_core_reset_wakenet_threshold,            \
        .set_vadnet_threshold     = afe_sr_core_set_vadnet_threshold,               \
        .get_vadnet_threshold     = afe_sr_core_get_vadnet_threshold,               \
        .set_vad_energy_threshold = afe_sr_core_set_vad_energy_threshold,           \
        .get_vad_energy_threshold = afe_sr_core_get_vad_energy_threshold,           \
        .disable_wakenet          = afe_sr_core_disable_wakenet,                    \
        .enable_wakenet           = afe_sr_core_enable_wakenet,                     \
        .disable_aec              = afe_sr_core_disable_aec,                        \
        .enable_aec               = afe_sr_core_enable_aec,                         \
        .disable_se               = afe_sr_core_disable_se,                         \
        .enable_se                = afe_sr_core_enable_se,                          \
        .disable_ns               = afe_sr_core_disable_ns,                         \
        .enable_ns                = afe_sr_core_enable_ns,                          \
        .disable_agc              = afe_sr_core_disable_agc,                        \
        .enable_agc               = afe_sr_core_enable_agc,                         \
        .disable_vad              = afe_sr_core_disable_vad,                        \
        .enable_vad               = afe_sr_core_enable_vad,                         \
        .reset_vad                = afe_sr_core_reset_vad,                          \
        .add_wakenet_model        = afe_sr_core_add_wakenet_model,                  \
        .get_doa_info             = afe_sr_core_get_doa_info,                       \
        .print_pipeline           = afe_sr_core_print_pipeline,                     \
        .destroy                  = afe_sr_core_destroy,                            \
    }

#ifdef __cplusplus
}
#endif
