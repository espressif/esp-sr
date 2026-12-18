FixBeam Beamforming
===================

:link_to_translation:`zh_CN:[中文]`

Overview
--------

FixBeam accepts four microphone channels at 16 kHz and emits one PCM16
channel. It is available on ESP32-P4, ESP32-S31, and ESP32-S3. The instance
and its working memory require 8-bit-capable PSRAM; creation fails instead of
falling back to internal RAM when suitable PSRAM is unavailable.

Public API
----------

Include ``esp_fixbeam.h``. The public lifecycle and streaming functions are:

- ``esp_fixbeam_create()``
- ``esp_fixbeam_process()``
- ``esp_fixbeam_set_output_beam()``
- ``esp_fixbeam_reset()`` and ``esp_fixbeam_flush()``
- ``esp_fixbeam_destroy()``

The API follows the ``esp_gsc`` style: create returns a handle or ``NULL``,
and the other functions return ``void``. The application must check the
created handle and pass valid pointers, a valid microphone count, and a valid
beam selection.

Coordinates and Channel Order
-----------------------------

Coordinates use meters in a right-handed Cartesian system. Looking from
above the array, 0 degrees points along +x and the beam angles increase
counter-clockwise: 90 degrees is +y, 180 degrees is -x, and 270 degrees is
-y. Coordinate entry ``i`` must describe audio channel ``i``.

``esp_fixbeam_create()`` requires all four coordinates. The calibrated UCA4
R5 cm coordinates are:

.. list-table::
   :header-rows: 1

   * - Channel
     - x (m)
     - y (m)
     - z (m)
   * - 0
     - 0.0493235491
     - 0
     - 0
   * - 1
     - 0.0010605989
     - 0.0493121449
     - 0
   * - 2
     - -0.0493235491
     - 0
     - 0
   * - 3
     - -0.0010605989
     - -0.0493121449
     - 0

.. note::

   The microphone coordinates above apply to
   ``ESP32-A1_4Mic_Sub V1.0 20260812``.

Input and Streaming
-------------------

The analysis frame is 1024 samples and the streaming hop is 512 samples.
Each ``esp_fixbeam_process()`` call therefore takes exactly ``4 x 512``
PCM16 samples in planar, channel-major order:
``[ch0(512), ch1(512), ch2(512), ch3(512)]``. It writes 512 mono PCM16
samples. The process call performs no allocation.

Select one of the fixed 0, 90, 180, or 270 degree beams during creation, or
change it later with ``esp_fixbeam_set_output_beam()``.

The stream has one 512-sample overlap tail. Before the first call, the
preceding input is treated as zero. After the final input block, call
``esp_fixbeam_flush()`` once to retrieve the pending 512 samples when the
complete tail is needed. A second flush without another process call reports
zero valid samples. Fixed-length applications may instead omit the tail and
trim zero-padded block output according to their latency policy.

Minimal Example
---------------

.. code-block:: c

   #include "esp_fixbeam.h"

   plane_coord_t mic_coord[ESP_FIXBEAM_MIC_NUM] = {
       { 0.0493235491f,  0.0f,          0.0f},
       { 0.0010605989f,  0.0493121449f, 0.0f},
       {-0.0493235491f,  0.0f,          0.0f},
       {-0.0010605989f, -0.0493121449f, 0.0f},
   };

   fixbeam_handle_t *fixbeam =
       esp_fixbeam_create(mic_coord, ESP_FIXBEAM_MIC_NUM,
                          ESP_FIXBEAM_BEAM_90_DEG);
   if (fixbeam == NULL) {
       /* Invalid arguments or insufficient PSRAM. */
       return;
   }

   int16_t input[ESP_FIXBEAM_MIC_NUM * ESP_FIXBEAM_HOP_SIZE] = {0};
   int16_t output[ESP_FIXBEAM_HOP_SIZE];
   esp_fixbeam_process(fixbeam, input, output);

   size_t valid_samples = 0;
   esp_fixbeam_flush(fixbeam, output, &valid_samples);
   esp_fixbeam_destroy(fixbeam);

Performance and Memory
----------------------

The following measurements use ESP-IDF
``v6.1-beta1-685-g6a9c44fe7e7``, a 512-sample/32 ms hop, and the maximum
configured CPU and PSRAM clocks:

- ESP32-P4: 400 MHz CPU and 250 MHz PSRAM
- ESP32-S31: 320 MHz CPU and 250 MHz PSRAM
- ESP32-S3: 240 MHz CPU and 80 MHz PSRAM

For a fixed 270-degree beam on a 10-second recording, excluding the first
20 warm-up hops:

.. list-table::
   :header-rows: 1

   * - Target
     - Average processing time
     - p95
     - Maximum
     - CPU usage
   * - ESP32-P4
     - 7.848 ms
     - 8.000 ms
     - 8.054 ms
     - 24.52%
   * - ESP32-S31
     - 11.182 ms
     - 11.354 ms
     - 11.443 ms
     - 34.94%
   * - ESP32-S3
     - 16.609 ms
     - 16.862 ms
     - 16.998 ms
     - 51.90%

Across the 0, 90, 180, and 270 degree beams, the worst average CPU usage is
25.01% on ESP32-P4, 35.55% on ESP32-S31, and 52.79% on ESP32-S3. The worst
measured frame times are 8.198 ms, 11.563 ms, and 17.167 ms respectively,
all below the 32 ms real-time budget.

One instance uses 699,240 bytes of PSRAM. The handle, algorithm state, audio
buffers, and workspaces reside in PSRAM. The FFT library additionally uses
96 bytes of shared internal-RAM metadata. The first process call allocates no
additional memory, and destroying the instance returns both heap deltas to
zero.

Error Handling
--------------

Create returns ``NULL`` for a null coordinate array, a microphone count other
than four, an invalid beam, or insufficient memory. The other functions
silently ignore invalid handles, pointers, and beam values without modifying
output or state. ``esp_fixbeam_destroy(NULL)`` is safe.
``esp_fixbeam_reset()`` clears state before a new independent stream. A handle
does not support concurrent calls.
