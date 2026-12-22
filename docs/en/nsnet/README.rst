Noise Suppression Model (NSNet)
================================

:link_to_translation:`zh_CN:[中文]`

NSNet is a deep-learning-based noise suppression model for low-power embedded MCUs.

Overview
--------

NSNet currently offers three models: **for maximum AI noise-suppression performance, use nsnet2; for a balance between noise reduction and speech distortion, use nsnet3; for int16 inference accelerated by a PIE coprocessor or ESP32-S3 Xtensa SIMD, use nsnet4.**

``nsnet2`` is a quantized neural noise suppression model with the following features:

- Sample rate: 16 kHz, 16-bit PCM
- Frame length: 1024 samples (64 ms), frame shift: 512 samples (32 ms)
- ERB-based spectral masking: the network estimates a time-frequency mask which is applied to the noisy spectrum
- Single-channel processing, plus a multi-channel shared-mask mode (see **Multi-Channel Shared-Mask Processing** below)
- Supported chips: ESP32-S3, ESP32-S31 and ESP32-P4

``nsnet3`` is a float32 noise suppression model with the following features:

- Sample rate: 16 kHz, 16-bit PCM
- Frame length: 512 samples (32 ms), frame shift: 256 samples (16 ms), for lower end-to-end latency
- ERB-based complex ratio mask (CRM): float32 inference with no quantization loss, and only 48.2K parameters (about 100 KB of weights)
- Single-channel processing, plus the same multi-channel shared-mask mode as nsnet2 (identical ``create_mc()`` / ``process_mc()`` semantics)
- Supported chips: ESP32-P4 and ESP32-S31. ESP32-S3 is not supported yet
- About 20% single-core CPU usage (measured on ESP32-P4 @ 400 MHz)

``nsnet4`` is an int16-quantized noise suppression model (GTCRN architecture) with the following features:

- Sample rate: 16 kHz, 16-bit PCM
- Frame length: 512 samples (32 ms), frame shift: 256 samples (16 ms), same as nsnet3
- ERB-based complex ratio mask (CRM): int16 fixed-point inference accelerated by the PIE coprocessor on ESP32-P4/S31 and Xtensa SIMD on ESP32-S3
- Weights (about 194 KB) are loaded from the model partition and shared between instances. Weights and per-instance state use PSRAM by default on ESP32-P4/S31/S3; ``SR_NSN_NSNET4_WEIGHTS_INTERNAL`` can move the shared weight block to internal SRAM
- Single-channel processing only: there is no multi-channel shared-mask backend (``create_mc()`` / ``process_mc()`` are ``NULL``)
- Supported chips: ESP32-P4, ESP32-S31 and ESP32-S3
- About 16% single-core CPU usage on ESP32-P4 @ 400 MHz; see the ESP32-S3 measurements below for its configuration and CPU usage

.. note::

   Select the model via ``idf.py menuconfig`` -> ``ESP Speech Recognition`` -> ``Select noise suppression model`` -> ``Deep noise suppression v2 (nsnet2)``, ``Deep noise suppression v3 (nsnet3)`` or ``Deep noise suppression v4 (nsnet4)``.

Use NSNet
---------

The interface is defined in ``esp_nsn_iface.h``. All operations go through the ``esp_nsn_iface_t`` function table, which is obtained from the model name. nsnet2 and nsnet3 implement **exactly the same** interface, so the application layer does not need to distinguish between them.

**Basic Flow (single channel):**

1. **Get the model interface and create an instance**

   .. code-block:: c

      #include "esp_nsn_iface.h"
      #include "esp_nsn_models.h"
      #include "model_path.h"

      srmodel_list_t *models = esp_srmodel_init("model");
      char *model_name = esp_srmodel_filter(models, ESP_NSNET_PREFIX, NULL);
      const esp_nsn_iface_t *nsnet = esp_nsnet_handle_from_name(model_name);
      esp_nsn_data_t *nsnet_data = nsnet->create(model_name);

2. **Process audio frames**

   Each call to ``process()`` consumes and returns ``get_samp_chunksize()`` samples — **the frame shift depends on the selected model** (512 samples = 32 ms for nsnet2, 256 samples = 16 ms for nsnet3); allocate buffers according to the returned value:

   .. code-block:: c

      int chunk = nsnet->get_samp_chunksize(nsnet_data);  // nsnet2: 512, nsnet3: 256
      int16_t in[chunk], out[chunk];
      nsnet->process(nsnet_data, in, out);

3. **Release resources**

   .. code-block:: c

      nsnet->destroy(nsnet_data);

Multi-Channel Shared-Mask Processing
------------------------------------

For multi-channel inputs (e.g., a microphone array), ``esp_nsn_iface_t`` provides ``create_mc()`` / ``process_mc()``: the ERB mask is estimated **once** from the reference channel and applied to every channel, so each additional channel only costs windowing/FFT/mask-application/IFFT/overlap-add instead of a full network pass. Both nsnet2 and nsnet3 support this mode with identical semantics.

.. code-block:: c

   /* 4 channels, channel 0 as the reference for mask estimation */
   esp_nsn_data_t *nsnet_data = nsnet->create_mc(model_name, 4, 0);

   int16_t *in[4]  = {ch0_in, ch1_in, ch2_in, ch3_in};   /* each entry: chunk samples */
   int16_t *out[4] = {ch0_out, ch1_out, ch2_out, ch3_out};
   nsnet->process_mc(nsnet_data, in, out);

Constraints and compatibility notes:

- ``channel_num`` ranges from 1 to 8; ``ref_channel`` must be smaller than ``channel_num``.
- ``create_mc()`` / ``process_mc()`` are appended at the end of ``esp_nsn_iface_t`` and are ``NULL`` for models that do not support multi-channel processing — check them before use (as done in the ``examples/nsnet`` application). nsnet4 has no multi-channel backend; use the single-channel ``create()`` / ``process()`` (per channel if needed).
- The single-channel ``create()`` is equivalent to ``create_mc(model_name, 1, 0)``; single-channel behavior is bit-exact with previous versions, and channel 0 of a multi-channel run is bit-identical to a single-channel run of the same input.

nsnet3 Weight Loading
---------------------

nsnet3 ships its weights as a private binary in the ``model`` partition (``nsnet3_data`` / ``nsnet3_index``, packaged and flashed when the ``SR_NSN_NSNET3`` Kconfig option is selected). The first instance's ``create()`` allocates one memory block and copies the weights into it tensor by tensor (with per-tensor name and length verification); the block is freed again when the last instance is destroyed, so a program that never uses nsnet3 pays nothing. The weights, streaming state and activation buffers all live in **PSRAM** (about 240 KB total) and use almost no internal SRAM. Targets without PSRAM automatically use internal SRAM.

nsnet4 Weight Loading and Memory Placement
------------------------------------------

nsnet4 ships its int16 weights as a private binary in the ``model`` partition (packaged and flashed when the ``SR_NSN_NSNET4`` Kconfig option is selected on ESP32-P4/S31/S3). On the first instance's ``create()`` the weight block (about 184 KB, including the activation LUTs derived from the model file) is parsed, verified record by record and placed in one shared heap block, reference-counted across instances and freed on the last ``destroy()``. Per-instance state (streaming history and the frame scratch area) adds about 170 KB per instance.

On ESP32-P4/S31/S3, everything lives in **PSRAM** by default. On ESP32-S3, the optimized default configuration uses 360052 bytes of PSRAM and 64 bytes of internal heap for one instance. Enabling ``SR_NSN_NSNET4_WEIGHTS_INTERNAL`` moves the shared 188736-byte weight block into internal SRAM; this is a library-build setting, so an application using the prebuilt library cannot change the placement through its own Kconfig. On ESP32-P4/S31, one instance uses about 350 KB of PSRAM with effectively zero internal-SRAM usage; internal weights can also improve inference speed in multi-instance pipelines such as nn_beamforming_v2.

Examples
--------

The ``examples/nsnet`` application demonstrates both interfaces:

- **SD card test**: reads a 16 kHz 16-bit WAV file from the SD card, processes **all** input channels (using ``create_mc()`` / ``process_mc()`` when the input has more than one channel, with channel 0 as the reference), writes the enhanced multi-channel WAV back, and reports CPU load, real-time factor and memory usage (also written to a performance log file on the SD card).
- **USB_SERIAL_JTAG streaming test**: streams audio between a host PC and the chip over the USB serial interface. On the host side, run:

  .. code-block:: bash

     python3 stream_host.py --port /dev/ttyACM1 --in test_4ch_in.wav --out out.wav

  The host sends interleaved 16 kHz 16-bit frames (``get_samp_chunksize()`` samples per channel per frame) and reads back the enhanced frames; the output WAV keeps the processed channel count.

Resource Consumption
--------------------

``nsnet3`` does not support ESP32-S3 yet. The ESP32-S3 numbers below cover ``nsnet2`` and ``nsnet4``.

Measured on ESP32-S3 v0.1 @ 240 MHz, Octal PSRAM 8 MB @ 80 MHz (flash @ 80 MHz):

.. list-table::
   :header-rows: 1
   :widths: 18 16 18 16 22 16

   * - Model (frame shift)
     - Channels
     - Internal RAM (KB)
     - PSRAM (KB)
     - Time per Frame (us)
     - CPU Usage (%)
   * - nsnet2 (32 ms)
     - 1
     - 8.4
     - 386.5
     - 8167
     - 25.52
   * - nsnet2 (32 ms)
     - 4 (shared mask)
     - 8.4
     - 423.7
     - 11412
     - 35.66
   * - nsnet4 (16 ms, default PSRAM weights)
     - 1
     - 0.1
     - 351.6
     - 10758
     - 67.24
   * - nsnet4 (16 ms, internal weights, PSRAM at 80 MHz)
     - 1
     - 184.8
     - 167.3
     - 9519
     - 59.5
   * - nsnet4 (16 ms, internal weights, PSRAM at 120 MHz)
     - 1
     - 184.8
     - 167.3
     - 9257
     - 57.9

.. note::

   - Test conditions: ESP32-S3 v0.1 @ 240 MHz, 32 KB instruction cache, 64 KB data cache, 64 B data-cache line. Octal PSRAM 8 MB @ 80 MHz.
   - Memory is the heap taken by ``create()`` or ``create_mc()`` and does not include the PCM buffer. CPU usage is the average ``process()`` time divided by the model's frame shift. The first 20 frames are dropped, and the following frames are averaged.
   - The default PSRAM configuration uses 360052 bytes of PSRAM and 64 bytes of internal heap. The streaming example adds its own audio buffers in PSRAM. The loaded model is ``nsnet4``.
   - The measurements process all 1746 frames of the 27.92-second ``Pub.wav`` fixture; two final runs are bit-identical. The optimized Unity result is 65.8%, down from 80.7% before optimization. Full-audio CPU falls from 82.41% to 67.24%, an 18.4% reduction in processing time.
   - The two internal-weight rows use the Unity three-second silence test (187 frames). PSRAM at 120 MHz lowers CPU from 59.5% to 57.9% with unchanged memory usage. The 120 MHz setup also enables a 120 MHz flash clock and Flash High Performance Mode. PSRAM speed was confirmed in the boot log; the board's flash model warned that HPM was unsupported, but all 16 nsnet4 tests passed. Octal PSRAM at 120 MHz is experimental and temperature-sensitive.

Measured on ESP32-P4 @ 400 MHz (OCT PSRAM @ 250 MHz, flash @ 80 MHz):

.. list-table::
   :header-rows: 1
   :widths: 20 16 18 22 24

   * - Model (frame shift)
     - Channels
     - Memory
     - Time per Frame (us)
     - CPU Usage (%)
   * - nsnet2 (32 ms)
     - 1
     - internal SRAM
     - 4534
     - 14.2
   * - nsnet2 (32 ms)
     - 4 (shared mask)
     - internal SRAM
     - 6476
     - 20.2
   * - nsnet3 (16 ms)
     - 1
     - PSRAM
     - 3418
     - 21.37
   * - nsnet3 (16 ms)
     - 1
     - internal SRAM
     - 3206
     - 20.04
   * - nsnet3 (16 ms)
     - 4 (shared mask)
     - PSRAM
     - 4318
     - 26.99
   * - nsnet3 (16 ms)
     - 4 (shared mask)
     - internal SRAM
     - 4018
     - 25.11
   * - nsnet4 (16 ms)
     - 1
     - PSRAM
     - 2623
     - 16.39

.. note::

   - With the shared-mask mode, each additional channel costs far less than an independent instance (about +1.7 CPU percentage points per channel for nsnet3).
   - nsnet3 scores a sample-by-sample SNR of 44.55 dB against the official golden streaming output.
   - nsnet4 (int16, PIE-accelerated) runs a single instance in about 350 KB of PSRAM with effectively zero internal-SRAM usage; its streaming output is bit-exact between ESP32-P4 and ESP32-S31.
   - DNSMOS is in :ref:`nsnet-dnsmos`.

Measured on ESP32-S31 @ 320 MHz, OCT PSRAM @ 250 MHz (nsnet3, 16 ms frame shift, flash @ 80 MHz):

.. list-table::
   :header-rows: 1
   :widths: 20 16 18 22 24

   * - Model (frame shift)
     - Channels
     - Memory
     - Time per Frame (us)
     - CPU Usage (%)
   * - nsnet3 (16 ms)
     - 1
     - PSRAM
     - 5680
     - 35.50
   * - nsnet3 (16 ms)
     - 1
     - internal SRAM
     - 4353
     - 27.21
   * - nsnet3 (16 ms)
     - 4 (shared mask)
     - PSRAM
     - 6815
     - 42.59
   * - nsnet3 (16 ms)
     - 4 (shared mask)
     - internal SRAM
     - 5387
     - 33.67
   * - nsnet4 (16 ms)
     - 1
     - PSRAM
     - 4370
     - 27.32

.. note::

   - nsnet3 also scores a sample-by-sample SNR of 44.55 dB on ESP32-S31 (against the official golden streaming output, identical to ESP32-P4).
   - At runtime nsnet3 occupies about 240 KB of PSRAM (about 100 KB of weights copied dynamically from the model partition on the first instance's ``create()`` and freed on the last ``destroy()``) and almost no internal SRAM; CPU usage follows the table above.
   - nsnet4 on ESP32-S31 uses the same memory layout as on ESP32-P4 (about 350 KB PSRAM, almost no internal SRAM) and produces bit-exact output.

.. _nsnet-dnsmos:

DNSMOS
------

ESP32-S3 and ESP32-P4 processed the same 16 kHz mono ``Pub.wav`` (446797 samples, 27.92 seconds). Two S3 runs produced bit-identical audio. DNSMOS scores and relative differences against the P4 output were:

.. list-table::
   :header-rows: 1
   :widths: 16 18 18 24

   * - Metric
     - ESP32-P4
     - ESP32-S3
     - Relative difference
   * - SIG
     - 1.7653
     - 1.7677
     - 0.136%
   * - BAK
     - 3.5185
     - 3.5758
     - 1.628%
   * - OVL
     - 1.4087
     - 1.4172
     - 0.604%

The arithmetic mean of the three relative differences is **0.789%**, and all three S3 scores are greater than or equal to the corresponding P4 scores. The test uses ESP32-S3 v0.1 @ 240 MHz with Octal PSRAM @ 80 MHz, ESP32-P4 v3.1 @ 400 MHz with PSRAM @ 250 MHz, and the official ``dnsmos_sig_bak_ovr.onnx`` model.

The following set is ``array_onemic_nnoise_20230608``, recorded to the Amazon acoustic certification standard.

.. list-table::
   :header-rows: 1
   :widths: 16 16

   * - Model
     - DNSMOS
   * - nsnet1
     - 2.4
   * - nsnet2
     - 2.71
