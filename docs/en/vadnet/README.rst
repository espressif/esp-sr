Voice Activaty Detection Model
==============================

:link_to_translation:`zh_CN:[中文]`

VADNet is a Voice Activaty Detection model built upon neural network for low-power embedded MCUs. 

Overview
--------

VADNet uses a model structure and data processing flow similar to WakeNet, for more details, you can refer to :doc:`WakeNet <../wake_word_engine/README>`

VADNet is trained by about 5,000 hours of Chinese data, 5,000 hours of English data, and 5,000 hours of multilingual data.


Use VADNet
-----------

-  Select VADNet model

    ::
        
        idf.py menuconfig
        ESP Speech Recognition -> Select voice activity detection -> voice activity detection (vadnet1 medium).

-  Run VADNet

    VADNet is currently included in the :doc:`AFE <../audio_front_end/README>`, which is enabled by default, and returns the detection results through the AFE fetch interface.

    The common vad setting is as follows:

    ::
        
        afe_config->vad_init = true           // Whether to initial vad in AFE pipeline. Default is true.
        afe_config->vad_min_noise_ms = 1000;  // The minimum duration of noise or silence in ms.
        afe_config->vad_min_speech_ms = 128;  // The minimum duration of speech in ms.
        afe_config->vad_delay_ms = 128;       // The delay between the first frame trigger of VAD and the first frame of speech data.
        afe_config->vad_mode = VAD_MODE_1;    // The larger the mode, the higher the speech trigger probability.
    
    If users want to enable/disable/reset VADNet temporarily, please use:

    ::

        afe_handle->disable_vad(afe_data);  // disable VADNet
        afe_handle->enable_vad(afe_data);   // enable VADNet
        afe_handle->reset_vad(afe_data);    // reset VADNet status

- VAD Cache

    There are two issues in the VAD settings that can cause a delay in the first frame trigger of speech.

    1. The inherent delay of the VAD algorithm itself. VAD cannot accurately trigger speech on the first frame and may delay by 1 to 3 frames.
    2. To avoid false triggers, the VAD is triggered when the continuous trigger duration reaches the `vad_min_speech_ms` parameter in AFE configuration.

    Due to the above two reasons, directly using the first frame trigger of VAD may cause the first word to be truncated. 
    To avoid this case, AFE V2.0 has added a VAD cache. You can determine whether a VAD cache needs to be saved by checking the vad_cache_size

    ::
       
        afe_fetch_result_t* result = afe_handle->fetch(afe_data); 
        if (result->vad_cache_size > 0) {
            printf("vad cache size: %d\n", result->vad_cache_size);
            fwrite(result->vad_cache, 1, result->vad_cache_size, fp);
        }

        printf("vad state: %s\n", res->vad_state==VAD_SILENCE ? "noise" : "speech");

Resource Consumption
--------------------

The tables below are measured with ``examples/vadnet`` on ``vadnet1_medium``, 1 to 5 channels. Each channel count calls ``create()`` once, with ``VAD_MODE_0``, a minimum speech length of 128 ms, and a minimum noise length of 1000 ms. The same mono clip is copied into every channel. Memory is the heap taken by ``create()`` and does not include the PCM buffer used for detection. CPU usage is the average ``detect()`` time divided by the 32 ms frame (512 samples at 16 kHz). ``detect()`` finishes one inference in 3 steps. The first 9 calls are dropped, and the next 111 calls are averaged. The energy threshold is -100 dBFS, and the measured time still includes the full model.

The figure compares single-core CPU usage on ESP32-P4, ESP32-S31, and ESP32-S3 for 1 to 5 channels.

.. only:: html

   .. figure:: ../../_static/VADNet_CPU_Usage_Comparison_EN.png
      :alt: CPU usage of vadnet1_medium with 1 to 5 channels on ESP32-P4, ESP32-S31, and ESP32-S3
      :width: 100%

      CPU usage is the average ``detect()`` time divided by the 32 ms frame length.

ESP32-S3
~~~~~~~~

.. list-table:: ESP32-S3, vadnet1_medium, 1 to 5 channels
   :header-rows: 1
   :widths: 12 18 16 18 16

   * - Channels
     - Internal RAM (KB)
     - PSRAM (KB)
     - Time per frame (us)
     - CPU usage (%)
   * - 1
     - 20.1
     - 299.2
     - 2264
     - 7.08
   * - 2
     - 24.3
     - 305.6
     - 3485
     - 10.89
   * - 3
     - 28.9
     - 311.9
     - 4712
     - 14.73
   * - 4
     - 33.3
     - 318.4
     - 5937
     - 18.55
   * - 5
     - 37.7
     - 324.7
     - 7160
     - 22.37

.. note::

   ESP32-S3 v0.1 at 240 MHz, instruction cache 32 KB, data cache 64 KB, data cache line 64 B. Octal PSRAM 8 MB at 80 MHz.

ESP32-S31
~~~~~~~~~

.. list-table:: ESP32-S31, vadnet1_medium, 1 to 5 channels
   :header-rows: 1
   :widths: 12 18 16 18 16

   * - Channels
     - Internal RAM (KB)
     - PSRAM (KB)
     - Time per frame (us)
     - CPU usage (%)
   * - 1
     - 19.8
     - 299.2
     - 1986
     - 6.21
   * - 2
     - 24.3
     - 305.6
     - 3240
     - 10.12
   * - 3
     - 28.8
     - 311.9
     - 4492
     - 14.04
   * - 4
     - 33.3
     - 318.4
     - 5739
     - 17.93
   * - 5
     - 37.7
     - 324.7
     - 6979
     - 21.81

.. note::

   ESP32-S31 v0.0 at 320 MHz, L1 instruction cache 16 KB, L1 data cache 64 KB, cache line 64 B. Octal PSRAM 16 MB at 250 MHz.

ESP32-P4
~~~~~~~~

.. list-table:: ESP32-P4, vadnet1_medium, 1 to 5 channels
   :header-rows: 1
   :widths: 12 18 16 18 16

   * - Channels
     - Internal RAM (KB)
     - PSRAM (KB)
     - Time per frame (us)
     - CPU usage (%)
   * - 1
     - 20.1
     - 299.2
     - 1321
     - 4.13
   * - 2
     - 24.3
     - 305.6
     - 2340
     - 7.31
   * - 3
     - 28.9
     - 311.9
     - 3351
     - 10.47
   * - 4
     - 33.3
     - 318.4
     - 4378
     - 13.68
   * - 5
     - 37.7
     - 324.7
     - 5378
     - 16.81

.. note::

   ESP32-P4 v3.1 at 400 MHz, L2 cache 256 KB, line size 128 B. HEX PSRAM 32 MB at 250 MHz.

