#pragma once

#include <stdbool.h>
#include "esp_aec.h"

/*
 * Internal back-end table. Each algorithm implements linear echo cancellation.
 * The public API adds NLP, float conversion and config strings on top.
 * Optional hooks stay NULL when a back end does not support them.
 */
typedef struct esp_aec_iface {
    const char *name;
    bool (*validate)(aec_config_t *config);
    void *(*create)(aec_config_t *config, int *frame_size);
    void (*process)(void *inst, int16_t *indata, int16_t *refdata, int16_t *outdata);
    void (*process_f32)(void *inst, int16_t *indata, int16_t *refdata, float *outdata);
    void (*linear_process_f32)(void *inst, int16_t *indata, int16_t *refdata, float *outdata);
    void (*nlp)(void *inst, int16_t *outdata);
    /**
     * Optional: run NLP for channel 0 only into a mono outdata buffer.
     * Used by MISO pipelines that keep linear multi-mic AEC for BSS and a
     * separate NLP bypass channel. Back ends that only ever emit one NLP
     * channel may leave this NULL; the public API falls back to nlp().
     */
    void (*nlp_first_channel)(void *inst, int16_t *outdata);
    aec_nlp_level_t (*set_nlp)(void *inst, aec_nlp_level_t level);
    int (*set_dr)(void *inst, aec_dr_mode_t dr_mode);
    void (*destroy)(void *inst);
} esp_aec_iface_t;

struct aec_handle {
    const esp_aec_iface_t *iface;
    void *inst;
    int frame_size;
    aec_config_t config;
};
