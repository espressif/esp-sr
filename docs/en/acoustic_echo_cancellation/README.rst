Acoustic Echo Cancellation (AEC)
================================

:link_to_translation:`zh_CN:[中文]`

Overview
--------

The ESP-SR AEC (Acoustic Echo Cancellation) module provides high-performance acoustic echo cancellation, effectively removing the echo of speaker playback captured by the microphone. It is widely used in scenarios such as voice wake-up, voice calls, and full-duplex human-machine interaction.

``AEC_MODE_SR_*`` (speech recognition) and ``AEC_MODE_VOIP_*`` (voice communication, VC) still run in this release. They will be removed in V3.1. New products should use FD, DRAEC, or AECNET.

.. list-table::
   :header-rows: 1
   :widths: 22 32 46

   * - Application Scenario
     - Mode
     - Description
   * - Speech Recognition (SR)
     - ``AEC_MODE_SR_LOW_COST``, ``AEC_MODE_SR_HIGH_PERF``
     - Linear AEC for wake-word recognition. Deprecated in V3.1. Use FD.
   * - Voice Communication (VC)
     - ``AEC_MODE_VOIP_LOW_COST``, ``AEC_MODE_VOIP_HIGH_PERF``
     - 8 kHz / 16 kHz call AEC. Deprecated in V3.1. Use FD.
   * - Full-Duplex Conversation (FD)
     - ``AEC_MODE_FD_LOW_COST``, ``AEC_MODE_FD_HIGH_PERF``
     - Linear filtering plus nonlinear residual suppression. Default choice for full-duplex dialogue.
   * - Far field (DRAEC)
     - ``AEC_MODE_DR_LOW_COST``, ``AEC_MODE_DR_HIGH_PERF``
     - Echo cancellation and dereverberation for one or more microphones. Use when room reverberation hurts recognition, including a single microphone. ``AFE_TYPE_FAR_FIELD`` selects this AEC.
   * - Residual echo, neural (AECNET)
     - ``AEC_MODE_AECNET1``
     - DRAEC linear cancellation followed by a neural network that suppresses the remaining echo. Use when playback is loud and DRAEC alone still leaves an audible echo.

.. note::

   Use ``AEC_MODE_FD_LOW_COST`` for general full-duplex products.
   Use DRAEC for far-field recognition on one or more microphones.
   Use AECNET when the residual echo after DRAEC is still a problem.

Usage
-----

The AEC module provides two integration methods:

Method 1: Directly Call the AEC API
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

Suitable for scenarios requiring fine-grained control over the AEC module. The header file is :project_file:`include/esp32s3/esp_aec.h`.

**Basic Flow:**

1. **Create an AEC instance**

   .. code-block:: c

      #include "esp_aec.h"

      aec_handle_t *aec = aec_create(
          16000,              // Sample rate (Hz), currently only 16000 is supported
          4,                  // Filter length, recommended value is 4, larger values consume more resources
          1,                  // Number of microphone channels
          AEC_MODE_FD_LOW_COST // Working mode. SR and VC modes are removed in V3.1.
      );

   Or use advanced configuration:

   .. code-block:: c

      aec_config_t config = {
          .mic_num       = 1,
          .ref_num       = 1,
          .out_num       = 1,
          .filter_length = 4,
          .sample_rate   = 16000,
          .caps          = MALLOC_CAP_PSRAM | MALLOC_CAP_8BIT,
          .mode          = AEC_MODE_FD_LOW_COST,
          .nlp_level     = AEC_NLP_LEVEL_AGGR,
      };
      aec_handle_t *aec = aec_create_from_config(&config);

2. **Get frame length**

   .. code-block:: c

      int frame_size = aec_get_chunksize(aec);

3. **Allocate audio buffers**

   .. code-block:: c

      int16_t *mic  = heap_caps_aligned_alloc(16, frame_size * sizeof(int16_t), MALLOC_CAP_8BIT);
      int16_t *ref  = heap_caps_aligned_alloc(16, frame_size * sizeof(int16_t), MALLOC_CAP_8BIT);
      int16_t *out  = heap_caps_aligned_alloc(16, frame_size * sizeof(int16_t), MALLOC_CAP_8BIT);

   .. warning::

      All input/output buffers must be **16-bit signed integers (int16_t)**, and it is recommended to allocate them with 16-byte alignment using ``heap_caps_aligned_alloc(16, ...)``.

4. **Process audio frames**

   Full processing (linear filtering + nonlinear processing):

   .. code-block:: c

      aec_process(aec, mic, ref, out);

5. **Release resources**

   .. code-block:: c

      aec_destroy(aec);
      free(mic); free(ref); free(out);

Method 2: Use via the AFE Module
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

Suitable for scenarios requiring multiple audio front-end algorithms such as AEC, NS (noise suppression), VAD (voice activity detection), and WakeNet (wake word detection) simultaneously. Please refer to the :doc:`Audio Front End <../audio_front_end/README>` for details.


NLP Level Description
---------------------

Nonlinear processing (NLP) is used to further suppress residual echo and can be configured via ``aec_nlp_level_t``. Currently, it is only effective for FD mode:

.. list-table::
   :header-rows: 1
   :widths: 30 70

   * - Level
     - Description
   * - ``AEC_NLP_LEVEL_NORMAL``
     - Normal level, moderate echo suppression, less damage to speech
   * - ``AEC_NLP_LEVEL_AGGR``
     - Aggressive level (default), stronger echo suppression, may affect near-end speech quality to some extent
   * - ``AEC_NLP_LEVEL_VERYAGGR``
     - Very aggressive level, strongest echo suppression, may have a greater impact on near-end speech quality


Resource Consumption
--------------------

ESP32-P4, ESP32-S31, and ESP32-S3 use the same AEC settings. Each chip has a measured table for 1 to 4 microphones. The ESP32-P4 and ESP32-S3 sections also keep the legacy single-channel SR and VC rows. Those rows will be removed in V3.1.

The figure compares CPU usage for the 12 configurations on one scale. The dashed line is 100% of one core. A bar to the right of that line does not finish within the frame time.

.. only:: html

   .. figure:: ../../_static/AEC_CPU_Usage_Comparison_EN.png
      :alt: CPU usage of FD, DR, and AECNET1 with 1 to 4 microphones on ESP32-P4, ESP32-S31, and ESP32-S3
      :width: 100%

      CPU usage is the average ``aec_process`` time divided by the frame length.

ESP32-S3
^^^^^^^^

Measured with ``examples/AEC`` on ESP32-S3 v0.1. The AEC settings match the ESP32-P4 and ESP32-S31 tables: ``aec_create(16000, 4, mic_num, mode)`` and then ``aec_process()``. Memory is the heap taken by ``aec_create``. CPU usage is the average ``aec_process`` time divided by the frame length.

.. list-table:: ESP32-S3, 1 to 4 microphones
  :header-rows: 1
  :widths: 18 10 16 14 20 14

  * - Mode
    - Mics
    - Internal RAM (KB)
    - PSRAM (KB)
    - Time per Frame (ms)
    - CPU Usage (%)
  * - FD_LOW_COST
    - 1
    - 12.4
    - 106.1
    - 6.48 / 32
    - 20.3
  * - FD_LOW_COST
    - 2
    - 12.4
    - 176.1
    - 12.91 / 32
    - 40.3
  * - FD_LOW_COST
    - 3
    - 12.4
    - 246.1
    - 19.31 / 32
    - 60.3
  * - FD_LOW_COST
    - 4
    - 12.4
    - 316.2
    - 26.24 / 32
    - 82.0
  * - DR_LOW_COST
    - 1
    - 0.2
    - 131.6
    - 6.07 / 32
    - 19.0
  * - DR_LOW_COST
    - 2
    - 0.2
    - 254.0
    - 9.60 / 32
    - 30.0
  * - DR_LOW_COST
    - 3
    - 0.2
    - 408.6
    - 14.16 / 32
    - 44.2
  * - DR_LOW_COST
    - 4
    - 0.2
    - 595.2
    - 20.24 / 32
    - 63.3
  * - AECNET1
    - 1
    - 14.2
    - 867.9
    - 34.35 / 64
    - 53.7
  * - AECNET1
    - 2
    - 28.2
    - 1695.0
    - 62.18 / 64
    - 97.2
  * - AECNET1
    - 3
    - 42.3
    - 2554.1
    - 91.80 / 64
    - 143.4
  * - AECNET1
    - 4
    - 56.3
    - 3445.3
    - 124.09 / 64
    - 193.9

.. note::

  - FD uses ``AEC_MODE_FD_LOW_COST``. DR uses ``AEC_MODE_DR_LOW_COST``. AECNET1 uses ``AEC_MODE_AECNET1``.
  - 16 kHz, ``filter_length`` 4, one reference channel. Output channels equal the microphone count. ``aec_process()`` includes NLP.
  - FD and DR frames are 32 ms. AECNET1 frames are 64 ms.
  - Test setting: ESP32-S3 v0.1 @ 240 MHz, 32 KB instruction cache, 64 KB data cache, 64-byte data-cache line. Octal PSRAM is 8 MB @ 80 MHz.
  - The average drops the first 8 frames and uses the next 48 frames of full-scale noise. PCM buffers are not included in the memory columns.
  - Three-microphone AECNET1 uses 143.4% of one core, and four-microphone AECNET1 uses 193.9%. Neither finishes one frame within the frame time on one core.

The table below keeps the earlier single-channel SR, VC, and FD numbers.

.. list-table::
  :header-rows: 1
  :widths: 20 15 15 20 20

  * - Mode
    - Internal RAM (KB)
    - PSRAM (KB)
    - Time per Frame (ms)
    - CPU Usage (%)
  * - SR_LOW_COST
    - 18.8
    - 64.0
    - 2.29 / 32
    - 7.2
  * - SR_HIGH_PERF
    - 8.2
    - 100.1
    - 4.51 / 32
    - 14.1
  * - VOIP_LOW_COST
    - 26.9
    - 64.1
    - 4.37 / 16
    - 27.3
  * - VOIP_HIGH_PERF
    - 69.2
    - 66.6
    - 5.05 / 16
    - 31.6
  * - FD_LOW_COST
    - 30.9
    - 90.0
    - 6.28 / 32
    - 19.6
  * - FD_HIGH_PERF
    - 20.3
    - 126.2
    - 8.08 / 32
    - 25.3

.. note::

  - SR/FD mode frame length is 32 ms, VOIP mode frame length is 16 ms.
  - Test setting: ESP32-S3 @ 240 MHz, CONFIG_ESP32S3_DATA_CACHE_64KB=y, CONFIG_ESP32S3_DATA_CACHE_LINE_64B=y.
  - Actual resource consumption may vary slightly depending on the chip model, compiler optimization level, and specific configuration.

ESP32-P4
^^^^^^^^

Measured with ``examples/AEC`` on ESP32-P4 v3.1. Each row calls ``aec_create(16000, 4, mic_num, mode)`` and then ``aec_process()``. Memory is the heap taken by ``aec_create``. CPU usage is the average ``aec_process`` time divided by the frame length.

.. list-table:: ESP32-P4, 1 to 4 microphones
  :header-rows: 1
  :widths: 18 10 16 14 20 14

  * - Mode
    - Mics
    - Internal RAM (KB)
    - PSRAM (KB)
    - Time per Frame (ms)
    - CPU Usage (%)
  * - FD_LOW_COST
    - 1
    - 12.4
    - 106.1
    - 3.00 / 32
    - 9.4
  * - FD_LOW_COST
    - 2
    - 12.4
    - 176.1
    - 5.84 / 32
    - 18.3
  * - FD_LOW_COST
    - 3
    - 12.4
    - 246.1
    - 8.73 / 32
    - 27.3
  * - FD_LOW_COST
    - 4
    - 12.4
    - 316.2
    - 12.01 / 32
    - 37.5
  * - DR_LOW_COST
    - 1
    - 0.2
    - 131.6
    - 1.75 / 32
    - 5.5
  * - DR_LOW_COST
    - 2
    - 0.2
    - 254.0
    - 3.04 / 32
    - 9.5
  * - DR_LOW_COST
    - 3
    - 0.2
    - 408.6
    - 5.60 / 32
    - 17.5
  * - DR_LOW_COST
    - 4
    - 0.2
    - 595.2
    - 7.90 / 32
    - 24.7
  * - AECNET1
    - 1
    - 14.2
    - 870.2
    - 14.30 / 64
    - 22.3
  * - AECNET1
    - 2
    - 28.3
    - 1699.4
    - 27.28 / 64
    - 42.6
  * - AECNET1
    - 3
    - 42.3
    - 2560.7
    - 41.26 / 64
    - 64.5
  * - AECNET1
    - 4
    - 56.3
    - 3454.1
    - 55.39 / 64
    - 86.5

.. note::

  - FD uses ``AEC_MODE_FD_LOW_COST``. DR uses ``AEC_MODE_DR_LOW_COST``. AECNET1 uses ``AEC_MODE_AECNET1``.
  - 16 kHz, ``filter_length`` 4, one reference channel. Output channels equal the microphone count. ``aec_process()`` includes NLP.
  - FD and DR frames are 32 ms. AECNET1 frames are 64 ms.
  - Test setting: ESP32-P4 v3.1 @ 400 MHz, ``CONFIG_CACHE_L2_CACHE_256KB=y``, ``CONFIG_CACHE_L2_CACHE_LINE_128B=y``, 32 MB PSRAM @ 250 MHz.
  - The average drops the first 8 frames and uses the next 48 frames of full-scale noise. PCM buffers are not included in the memory columns.

The table below keeps the earlier single-channel SR, VC, and FD numbers.

.. list-table::
  :header-rows: 1
  :widths: 20 15 15 20 20

  * - Mode
    - Internal RAM (KB)
    - PSRAM (KB)
    - Time per Frame (ms)
    - CPU Usage (%)
  * - SR_LOW_COST
    - 18.8
    - 64.0
    - 2.66 / 32
    - 8.3
  * - SR_HIGH_PERF
    - 8.2
    - 100.1
    - 2.72 / 32
    - 8.5
  * - VOIP_LOW_COST
    - 26.9
    - 64.1
    - 2.34 / 16
    - 14.6
  * - VOIP_HIGH_PERF
    - 69.4
    - 66.6
    - 2.60 / 16
    - 16.3
  * - FD_LOW_COST
    - 18.9
    - 102.1
    - 3.69 / 32
    - 11.5
  * - FD_HIGH_PERF
    - 8.3
    - 138.2
    - 3.73 / 32
    - 11.7

.. note::

  - SR/FD mode frame length is 32 ms, VOIP mode frame length is 16 ms.
  - Test setting: ESP32-P4 @ 400 MHz, CONFIG_CACHE_L2_CACHE_256KB=y, CONFIG_CACHE_L2_CACHE_LINE_128B=y.
  - Actual resource consumption may vary slightly depending on the chip model, compiler optimization level, and specific configuration.

ESP32-S31
^^^^^^^^^

Measured with ``examples/AEC`` on ESP32-S31 v0.0. The AEC settings match the ESP32-P4 table: ``aec_create(16000, 4, mic_num, mode)`` and then ``aec_process()``. Memory is the heap taken by ``aec_create``. CPU usage is the average ``aec_process`` time divided by the frame length.

.. list-table:: ESP32-S31, 1 to 4 microphones
  :header-rows: 1
  :widths: 18 10 16 14 20 14

  * - Mode
    - Mics
    - Internal RAM (KB)
    - PSRAM (KB)
    - Time per Frame (ms)
    - CPU Usage (%)
  * - FD_LOW_COST
    - 1
    - 12.4
    - 106.1
    - 4.14 / 32
    - 12.9
  * - FD_LOW_COST
    - 2
    - 12.4
    - 176.1
    - 8.45 / 32
    - 26.4
  * - FD_LOW_COST
    - 3
    - 12.4
    - 246.1
    - 12.64 / 32
    - 39.5
  * - FD_LOW_COST
    - 4
    - 12.4
    - 316.2
    - 17.14 / 32
    - 53.6
  * - DR_LOW_COST
    - 1
    - 0.2
    - 131.6
    - 2.88 / 32
    - 9.0
  * - DR_LOW_COST
    - 2
    - 0.2
    - 254.0
    - 5.14 / 32
    - 16.1
  * - DR_LOW_COST
    - 3
    - 0.2
    - 408.6
    - 7.69 / 32
    - 24.0
  * - DR_LOW_COST
    - 4
    - 0.2
    - 595.2
    - 10.83 / 32
    - 33.8
  * - AECNET1
    - 1
    - 14.1
    - 867.9
    - 21.23 / 64
    - 33.2
  * - AECNET1
    - 2
    - 28.3
    - 1695.0
    - 40.58 / 64
    - 63.4
  * - AECNET1
    - 3
    - 42.4
    - 2554.2
    - 60.90 / 64
    - 95.2
  * - AECNET1
    - 4
    - 56.3
    - 3445.3
    - 81.38 / 64
    - 127.2

.. note::

  - FD uses ``AEC_MODE_FD_LOW_COST``. DR uses ``AEC_MODE_DR_LOW_COST``. AECNET1 uses ``AEC_MODE_AECNET1``.
  - 16 kHz, ``filter_length`` 4, one reference channel. Output channels equal the microphone count. ``aec_process()`` includes NLP.
  - FD and DR frames are 32 ms. AECNET1 frames are 64 ms.
  - Test setting: ESP32-S31 v0.0 @ 320 MHz. This chip has no 400 MHz option and no L2 cache. L1 instruction cache is 16 KB and L1 data cache is 64 KB. Octal PSRAM is 16 MB @ 250 MHz.
  - The average drops the first 8 frames and uses the next 48 frames of full-scale noise. PCM buffers are not included in the memory columns.
  - Four-microphone AECNET1 uses 127.2% of one core, so one frame does not finish within the frame time.


Test Audio Resources
--------------------

.. list-table::
   :header-rows: 1
   :widths: 30 70

   * - File Name
     - Description
   * - :download:`aec_in_far.wav <../../_static/aec_in_far.wav>`
     - Far-end signal (speaker playback reference signal)
   * - :download:`aec_in_near.wav <../../_static/aec_in_near.wav>`
     - Near-end signal (microphone signal containing echo)
   * - :download:`aec_test_sr.wav <../../_static/aec_test_sr.wav>`
     - SR mode test audio
   * - :download:`aec_test_voip.wav <../../_static/aec_test_voip.wav>`
     - VOIP mode test audio
   * - :download:`aec_test_fd.wav <../../_static/aec_test_fd.wav>`
     - FD mode test audio
