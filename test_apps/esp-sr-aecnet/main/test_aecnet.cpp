/* AECNET1 unit & sanity tests for ESP-SR.

   This example code is in the Public Domain (or CC0 licensed, at your option.)

   Unless required by applicable law or agreed to in writing, this
   software is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR
   CONDITIONS OF ANY KIND, either express or implied.
*/

#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "unity.h"

#include "audio_test_file.h"
#include "esp_aec.h"
#include "model_path.h"

#define AECNET1_SAMPLE_RATE    16000
#define AECNET1_WARMUP_FRAMES  4
#define AECNET1_SYNTH_FRAMES   40
#define AECNET1_SYNTH_WARMUP   10
#define AECNET1_ECHO_DELAY1    64
#define AECNET1_ECHO_DELAY2    96

static aec_config_t make_aecnet1_config(void)
{
    uint32_t caps = (heap_caps_get_total_size(MALLOC_CAP_SPIRAM) > 0)
                        ? (MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)
                        : (MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    aec_config_t cfg = {
        .mic_num          = 1,
        .ref_num          = 1,
        .out_num          = 1,
        .filter_length    = 5,
        .sample_rate      = AECNET1_SAMPLE_RATE,
        .caps             = caps,
        .mode             = AEC_MODE_AECNET1,
        .nlp_level        = AEC_NLP_LEVEL_AGGR,
        .dr_filter_length = 5,
        .dr_delay         = 2,
        .dr_mode          = AEC_DR_MODE_ENABLED,
    };
    return cfg;
}

TEST_CASE("aecnet1 create/destroy API & memory leak", "[aecnet]")
{
    vTaskDelay(500 / portTICK_PERIOD_MS);
    int start_size = heap_caps_get_free_size(MALLOC_CAP_8BIT);
    int start_internal_size = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);

    srmodel_list_t *models = esp_srmodel_init("model");
    TEST_ASSERT_NOT_NULL(models);

    aec_config_t cfg = make_aecnet1_config();
    int64_t t0 = esp_timer_get_time();
    aec_handle_t *aec = aec_create_from_config(&cfg);
    int64_t t1 = esp_timer_get_time();
    TEST_ASSERT_NOT_NULL(aec);

    printf("create latency: %lld ms\n", (long long)((t1 - t0) / 1000));
    int create_size = start_size - heap_caps_get_free_size(MALLOC_CAP_8BIT);
    int create_internal_size = start_internal_size - heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    printf("Internal RAM: %d, PSRAM: %d\n", create_internal_size, create_size - create_internal_size);

    TEST_ASSERT_EQUAL(1024, aec_get_chunksize(aec));
    TEST_ASSERT_NOT_NULL(aec_get_mode_string(AEC_MODE_AECNET1));
    aec_print_config(aec);
    TEST_ASSERT_EQUAL(0, aec_set_dr_mode(aec, AEC_DR_MODE_AEC_ONLY));
    TEST_ASSERT_EQUAL(0, aec_set_dr_mode(aec, AEC_DR_MODE_ENABLED));

    aec_destroy(aec);
    esp_srmodel_deinit(models);

    int first_end_size = heap_caps_get_free_size(MALLOC_CAP_8BIT);
    int last_end_size = first_end_size;
    int mem_leak = start_size - last_end_size;
    printf("create&destroy times: 1, memory leak: %d\n", mem_leak);

    for (int i = 0; i < 5; i++) {
        models = esp_srmodel_init("model");
        TEST_ASSERT_NOT_NULL(models);

        aec = aec_create_from_config(&cfg);
        TEST_ASSERT_NOT_NULL(aec);
        TEST_ASSERT_EQUAL(1024, aec_get_chunksize(aec));

        aec_destroy(aec);
        esp_srmodel_deinit(models);

        last_end_size = heap_caps_get_free_size(MALLOC_CAP_8BIT);
        mem_leak = start_size - last_end_size;
        printf("create&destroy times: %d, memory leak: %d\n", i + 2, mem_leak);
    }

    /* First create caches the 1 KB OLA Hann window and esp-dl module registry once;
     * subsequent cycles must not grow monotonically (allow <= 64 B TLSF jitter). */
    int delta = first_end_size - last_end_size;
    if (delta < 0) {
        delta = -delta;
    }
    TEST_ASSERT_TRUE(mem_leak < 4096 && delta <= 64);
}

TEST_CASE("aecnet1 process API & cpu loading (recorded audio)", "[aecnet]")
{
    vTaskDelay(500 / portTICK_PERIOD_MS);
    srmodel_list_t *models = esp_srmodel_init("model");
    TEST_ASSERT_NOT_NULL(models);

    aec_config_t cfg = make_aecnet1_config();
    aec_handle_t *aec = aec_create_from_config(&cfg);
    TEST_ASSERT_NOT_NULL(aec);

    const int frame_size = aec_get_chunksize(aec);
    const size_t frame_bytes = (size_t)frame_size * sizeof(int16_t);
    int16_t *mic_frame = (int16_t *)heap_caps_aligned_alloc(16, frame_bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    int16_t *ref_frame = (int16_t *)heap_caps_aligned_alloc(16, frame_bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    int16_t *out_frame = (int16_t *)heap_caps_aligned_alloc(16, frame_bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    float *out_f32 = (float *)heap_caps_aligned_alloc(16, (size_t)frame_size * sizeof(float), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    TEST_ASSERT_NOT_NULL(mic_frame);
    TEST_ASSERT_NOT_NULL(ref_frame);
    TEST_ASSERT_NOT_NULL(out_frame);
    TEST_ASSERT_NOT_NULL(out_f32);

    const size_t total_samples_avail =
        (sizeof(audio_mic_file) < sizeof(audio_ref_file) ? sizeof(audio_mic_file) : sizeof(audio_ref_file)) / sizeof(int16_t);
    int chunks = 0;
    int measured_frames = 0;
    int64_t rls_us_sum = 0;
    int64_t nn_us_sum = 0;
    int64_t core_us_sum = 0;
    uint64_t out_energy = 0;

    while ((size_t)(chunks + 1) * (size_t)frame_size <= total_samples_avail) {
        memcpy(mic_frame, audio_mic_file + chunks * frame_size, frame_bytes);
        memcpy(ref_frame, audio_ref_file + chunks * frame_size, frame_bytes);

        int64_t t0 = esp_timer_get_time();
        aec_linear_process(aec, mic_frame, ref_frame, NULL);
        int64_t t1 = esp_timer_get_time();
        int n_out = aec_nlp_process(aec, out_frame);
        int64_t t2 = esp_timer_get_time();
        TEST_ASSERT_EQUAL(frame_size, n_out);

        if (chunks >= AECNET1_WARMUP_FRAMES) {
            rls_us_sum += (t1 - t0);
            nn_us_sum += (t2 - t1);
            core_us_sum += (t2 - t0);
            measured_frames++;
            for (int i = 0; i < frame_size; i++) {
                out_energy += (uint64_t)((int32_t)out_frame[i] * (int32_t)out_frame[i]);
            }
        }
        chunks++;
    }

    /* Also exercise aec_process() and aec_process_f32() on the first frame. */
    memcpy(mic_frame, audio_mic_file, frame_bytes);
    memcpy(ref_frame, audio_ref_file, frame_bytes);
    aec_process(aec, mic_frame, ref_frame, out_frame);
    aec_process_f32(aec, mic_frame, ref_frame, out_f32);
    for (int i = 0; i < frame_size; i++) {
        TEST_ASSERT_TRUE(isfinite(out_f32[i]));
        TEST_ASSERT_TRUE(out_f32[i] >= -2.0f && out_f32[i] <= 2.0f);
    }

    const double rls_avg_us = measured_frames > 0 ? (double)rls_us_sum / measured_frames : 0.0;
    const double nn_avg_us = measured_frames > 0 ? (double)nn_us_sum / measured_frames : 0.0;
    const double core_avg_us = measured_frames > 0 ? (double)core_us_sum / measured_frames : 0.0;
    const double frame_us = (double)frame_size * 1e6 / AECNET1_SAMPLE_RATE;
    const double load_pct = core_avg_us * 100.0 / frame_us;
    const double rtf_core = core_avg_us / frame_us;

    printf("AECNET1 recorded audio (%d chunks, %d ms): rls_avg=%.0fus nn_avg=%.0fus core_avg=%.0fus "
           "load=%.1f%% rtf=%.3f out_energy=%llu\n",
           chunks,
           chunks * frame_size * 1000 / AECNET1_SAMPLE_RATE,
           rls_avg_us,
           nn_avg_us,
           core_avg_us,
           load_pct,
           rtf_core,
           (unsigned long long)out_energy);

    heap_caps_free(mic_frame);
    heap_caps_free(ref_frame);
    heap_caps_free(out_frame);
    heap_caps_free(out_f32);
    aec_destroy(aec);
    esp_srmodel_deinit(models);

    TEST_ASSERT_TRUE(chunks > 10);
    TEST_ASSERT_TRUE(out_energy > 0);
    TEST_ASSERT_TRUE(rtf_core < 1.0);
}

TEST_CASE("aecnet1 echo suppression sanity (synthetic echo)", "[aecnet]")
{
    vTaskDelay(500 / portTICK_PERIOD_MS);
    srmodel_list_t *models = esp_srmodel_init("model");
    TEST_ASSERT_NOT_NULL(models);

    aec_handle_t *aec = aec_create(AECNET1_SAMPLE_RATE, 5, 1, AEC_MODE_AECNET1);
    TEST_ASSERT_NOT_NULL(aec);

    const int frame_size = aec_get_chunksize(aec);
    const int total_samples = AECNET1_SYNTH_FRAMES * frame_size;
    int16_t *ref_hist = (int16_t *)heap_caps_calloc((size_t)total_samples + AECNET1_ECHO_DELAY2,
                                                    sizeof(int16_t),
                                                    MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    int16_t *mic_frame = (int16_t *)heap_caps_aligned_alloc(16, (size_t)frame_size * sizeof(int16_t), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    int16_t *ref_frame = (int16_t *)heap_caps_aligned_alloc(16, (size_t)frame_size * sizeof(int16_t), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    int16_t *out_frame = (int16_t *)heap_caps_aligned_alloc(16, (size_t)frame_size * sizeof(int16_t), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    TEST_ASSERT_NOT_NULL(ref_hist);
    TEST_ASSERT_NOT_NULL(mic_frame);
    TEST_ASSERT_NOT_NULL(ref_frame);
    TEST_ASSERT_NOT_NULL(out_frame);

    /* Generate deterministic speech-band far-end signal (multi-tone + low-pass noise). */
    uint32_t rng = 0x12345678U;
    float lp = 0.0f;
    for (int n = 0; n < total_samples; n++) {
        rng = rng * 1664525U + 1013904223U;
        float white = ((float)(int32_t)(rng >> 16) / 32768.0f) - 1.0f;
        lp = 0.7f * lp + 0.3f * white;
        float t = (float)n / (float)AECNET1_SAMPLE_RATE;
        float env = 0.55f + 0.45f * sinf(2.0f * (float)M_PI * 3.0f * t);
        float tone = 0.35f * sinf(2.0f * (float)M_PI * 440.0f * t) +
                     0.25f * sinf(2.0f * (float)M_PI * 1100.0f * t) +
                     0.20f * sinf(2.0f * (float)M_PI * 2300.0f * t);
        float sample = env * (0.6f * tone + 0.4f * lp) * 14000.0f;
        if (sample > 32767.0f) sample = 32767.0f;
        if (sample < -32768.0f) sample = -32768.0f;
        ref_hist[AECNET1_ECHO_DELAY2 + n] = (int16_t)lrintf(sample);
    }

    double mic_energy = 0.0;
    double out_energy = 0.0;
    int64_t proc_us = 0;

    for (int f = 0; f < AECNET1_SYNTH_FRAMES; f++) {
        int base = AECNET1_ECHO_DELAY2 + f * frame_size;
        for (int i = 0; i < frame_size; i++) {
            ref_frame[i] = ref_hist[base + i];
            float echo = 0.60f * (float)ref_hist[base + i - AECNET1_ECHO_DELAY1] +
                         0.15f * (float)ref_hist[base + i - AECNET1_ECHO_DELAY2];
            mic_frame[i] = (int16_t)lrintf(echo);
        }

        int64_t t0 = esp_timer_get_time();
        aec_process(aec, mic_frame, ref_frame, out_frame);
        proc_us += esp_timer_get_time() - t0;

        if (f >= AECNET1_SYNTH_WARMUP) {
            for (int i = 0; i < frame_size; i++) {
                mic_energy += (double)mic_frame[i] * (double)mic_frame[i];
                out_energy += (double)out_frame[i] * (double)out_frame[i];
            }
        }
    }

    double erle_db = 10.0 * log10((mic_energy + 1.0) / (out_energy + 1.0));
    double audio_us = (double)total_samples * 1e6 / AECNET1_SAMPLE_RATE;
    double rtf = (double)proc_us / audio_us;
    printf("AECNET1 synthetic echo (%d frames): mic_energy=%.0f out_energy=%.0f ERLE=%.2f dB rtf=%.3f\n",
           AECNET1_SYNTH_FRAMES, mic_energy, out_energy, erle_db, rtf);

    heap_caps_free(ref_hist);
    heap_caps_free(mic_frame);
    heap_caps_free(ref_frame);
    heap_caps_free(out_frame);
    aec_destroy(aec);
    esp_srmodel_deinit(models);

    TEST_ASSERT_TRUE(mic_energy > 0.0);
    TEST_ASSERT_TRUE(erle_db > 6.0);
    TEST_ASSERT_TRUE(rtf < 1.0);
}
