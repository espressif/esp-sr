NN Beamforming
==============

:link_to_translation:`zh_CN:[中文]`

Overview
--------

The ESP-SR NN Beamforming module is an end-to-end deep-learning beamforming algorithm: the multi-channel microphone audio is jointly spatial-filtered and spectrally enhanced by a neural network, which directly produces a single-channel enhanced speech output. A single algorithm covers the array noise-reduction needs of products such as conference systems, voice recorders, and recording cards — no array calibration or multi-algorithm cascading required.

NN Beamforming has the following features:

- Sample rate: 16 kHz, 16-bit PCM
- Frame shift: 256 samples (16 ms)
- Multi-channel input (2–8 channels, configured at runtime), single-channel output
- End-to-end deep learning: no microphone array geometry configuration required, adapts to arbitrary array shapes
- End-to-end algorithmic latency: 48 ms
- Per-frame hot data (SCMs, spectrum buffers, etc.) resides in internal RAM; large tables such as model weights stay in PSRAM; zero malloc on the processing path
- Supported chip: ESP32-P4

Usage
-----

The interface is defined in ``esp_nnbf.h``. Before use, load the neural network model and obtain the model name via ``esp_srmodel_init()`` / ``esp_srmodel_filter()``, then configure the pipeline with ``esp_nnbf_config_t``.

**Basic flow:**

1. **Load the model and fill in the configuration**

   .. code-block:: c

      #include "esp_nsn_models.h"
      #include "model_path.h"
      #include "esp_nnbf.h"

      srmodel_list_t *models = esp_srmodel_init("model");
      char *model_name = esp_srmodel_filter(models, ESP_NSNET_PREFIX, NULL);

      esp_nnbf_config_t cfg;
      esp_nnbf_default_config(&cfg);   /* default: 4 channels, ref channel 0 */

2. **Create a beamforming instance**

   .. code-block:: c

      esp_nnbf_data_t *bf = esp_nnbf_create(model_name, &cfg);

3. **Process audio frames**

   Each call to ``esp_nnbf_process()`` consumes ``channel_num`` inputs of ``esp_nnbf_get_samp_chunksize()`` samples each (256, i.e. 16 ms) and produces 256 single-channel samples. The input layout is planar (per-channel):

   .. code-block:: c

      int chunk = esp_nnbf_get_samp_chunksize(bf);  /* 256 */
      int16_t *in[4] = {ch0, ch1, ch2, ch3};        /* each entry: chunk samples */
      int16_t out[chunk];
      esp_nnbf_process(bf, in, out);

4. **Release resources**

   .. code-block:: c

      esp_nnbf_destroy(bf);

Common ``esp_nnbf_config_t`` parameters:

.. list-table::
   :header-rows: 1
   :widths: 22 14 64

   * - Parameter
     - Default
     - Description
   * - ``channel_num``
     - 4
     - Number of input channels, 2–8 (``ESP_NNBF_MAX_CHANNELS``)
   * - ``ref_channel``
     - 0
     - Reference channel; must be smaller than ``channel_num``

.. note::

   The remaining fields of the configuration structure are algorithm tuning parameters; keeping the default values is recommended.

Examples
--------

The ``examples/nn_beamforming`` application demonstrates streaming multi-channel audio between a host PC and the chip over USB_SERIAL_JTAG: the host sends 16 kHz 16-bit multi-channel PCM frame by frame, and the chip returns the single-channel beamformed output. On the host side, run:

.. code-block:: bash

   cd examples/nn_beamforming
   idf.py -DSDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.defaults.esp32p4" build flash -p /dev/ttyACM1
   python3 stream_host.py --port /dev/ttyACM1 --in test_4ch_in.wav --out out.wav

   # batch-process a directory of multi-channel WAVs
   python3 stream_host.py --port /dev/ttyACM1 --batch <wav_dir> --out_dir <out_dir>

When streaming finishes, the host script prints the average per-frame time and CPU usage statistics.

Resource Consumption
--------------------

Measured on ESP32-P4 @ 400 MHz (HEX PSRAM @ 250 MHz, flash @ 80 MHz, 4-channel input):

.. list-table::
   :header-rows: 1
   :widths: 30 32 26

   * - Scenario
     - Time per Frame (ms / 16 ms)
     - CPU Usage (%)
   * - Real-audio streaming
     - 9.98
     - 62.4
   * - Silence input
     - 8.93
     - 55.8

.. note::

   - At runtime the module occupies about 370 KB of PSRAM (including about 100 KB of model weights, loaded when the first instance is created; about 237 KB with the post-filter disabled) plus about 91 KB of internal RAM for per-frame hot data (spatial covariance matrices, spectrum buffers, etc.); buffers automatically fall back to PSRAM when internal RAM is short.
   - Unit test (create/destroy ×7 loop) result: 0 B PSRAM leak, internal RAM does not grow with iterations; all test cases pass.

Noise Reduction Performance
---------------------------

Two objective evaluations were performed with on-device streaming on ESP32-P4 @ 400 MHz (HEX PSRAM @ 250 MHz), using the DNSMOS objective score (OVL/SIG/BAK, higher is better). The reference baseline is a single-channel deep-learning noise suppression algorithm evaluated on the reference channel (ch0).

**Synthetic dataset (54 samples)**

4-channel synthetic samples covering 18 noise types × 3 SNRs (-5/0/+5 dB):

.. list-table::
   :header-rows: 1
   :widths: 40 15 15 15

   * - Configuration
     - OVL
     - SIG
     - BAK
   * - Raw noisy input
     - 1.934
     - 3.200
     - 2.008
   * - Single-channel deep-learning noise suppression baseline
     - 2.688
     - 3.207
     - 3.827
   * - NN Beamforming
     - 2.884
     - 3.401
     - 3.928

Per-SNR breakdown:

.. list-table::
   :header-rows: 1
   :widths: 16 16 16 16 16

   * - SNR
     - raw OVL
     - nsnet3 OVL
     - NNBF OVL
     - Delta
   * - -5 dB
     - 1.742
     - 2.538
     - 2.776
     - +0.238
   * - 0 dB
     - 1.933
     - 2.710
     - 2.900
     - +0.190
   * - +5 dB
     - 2.127
     - 2.817
     - 2.975
     - +0.159

NN Beamforming improves the mean OVL by +0.196 over the baseline — the stronger the noise, the larger the advantage.

**Real-world recordings (15 samples)**

4-channel real-world recordings covering 7 noise scenes at two incidence angles (0°/45°), plus one surround-noise recording (15–50 s each):

.. list-table::
   :header-rows: 1
   :widths: 40 15 15 15

   * - Configuration
     - OVL
     - SIG
     - BAK
   * - Raw noisy input
     - 1.455
     - 1.863
     - 1.846
   * - Single-channel deep-learning noise suppression baseline
     - 2.490
     - 2.984
     - 3.982
   * - NN Beamforming
     - 2.620
     - 3.096
     - 4.026

NN Beamforming improves the mean OVL by +0.129 over the baseline, with consistent gains at both incidence angles (+0.155 at 0°, +0.131 at 45°).

NN Beamforming v2
=================

Overview
--------

NN Beamforming v2 combines neural-network noise suppression with multi-channel spatial filtering: a neural network first estimates the speech and noise components on the reference channel, and the multi-channel inputs are then adaptively fused into the single-channel enhanced speech output using the spatial information across channels.

NN Beamforming v2 has the following features:

- Sample rate: 16 kHz, 16-bit PCM; frame shift 256 samples (16 ms)
- Multi-channel input (2–8 channels), single-channel output; planar (per-channel) input layout
- End-to-end algorithmic latency: 16 ms for sequential processing; 32 ms for the ESP32-S3 dual-core pipeline with post-filter enabled
- Model weights reside in PSRAM; runtime data prefers internal RAM and falls back to PSRAM automatically; zero malloc on the processing path
- Supported chips: ESP32-S3, ESP32-P4 and ESP32-S31

Usage
-----

The interface is defined in ``esp_nnbf2.h``. Before use, load the neural network model and obtain the model name via ``esp_srmodel_init()`` / ``esp_srmodel_filter()``, then:

.. code-block:: c

   #include "esp_nsn_models.h"
   #include "model_path.h"
   #include "esp_nnbf2.h"

   srmodel_list_t *models = esp_srmodel_init("model");
   char *model_name = esp_srmodel_filter(models, ESP_NSNET_PREFIX, NULL);

   esp_nnbf2_config_t cfg;
   esp_nnbf2_default_config(&cfg);   /* default: 4 channels, ref channel 0 */
   esp_nnbf2_data_t *bf = esp_nnbf2_create(model_name, &cfg);

   int chunk = esp_nnbf2_get_samp_chunksize(bf);  /* 256 */
   int16_t *in[4] = {ch0, ch1, ch2, ch3};         /* each entry: chunk samples */
   int16_t out[chunk];
   esp_nnbf2_process(bf, in, out);

   esp_nnbf2_destroy(bf);

Common ``esp_nnbf2_config_t`` parameters:

.. list-table::
   :header-rows: 1
   :widths: 22 14 64

   * - Parameter
     - Default
     - Description
   * - ``channel_num``
     - 4
     - Number of input channels, 2–8 (``ESP_NNBF2_MAX_CHANNELS``)
   * - ``ref_channel``
     - 0
     - Reference channel the target speech is anchored to

.. note::

   The remaining fields of the configuration structure are algorithm tuning parameters; keeping the default values is recommended.

Examples
--------

The ``examples/nn_beamforming_v2`` application streams multi-channel audio between a host PC and the chip: the host sends 16 kHz 16-bit multi-channel PCM frame by frame, and the chip returns the single-channel processed output. On ESP32-P4 the console is USB_SERIAL_JTAG; on ESP32-S3 and ESP32-S31 it is the UART port (custom baud rate 921600, pass ``--baud`` accordingly):

.. code-block:: bash

   cd examples/nn_beamforming_v2
   idf.py build flash -p /dev/ttyACM0                          # ESP32-P4
   python3 stream_host.py --port /dev/ttyACM0 --in test_4ch_in.wav --out out.wav

   idf.py --preview -DIDF_TARGET=esp32s31 build flash -p /dev/ttyUSB2   # ESP32-S31
   python3 stream_host.py --port /dev/ttyUSB2 --baud 921600 --in test_4ch_in.wav --out out.wav

   idf.py -DSDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.defaults.esp32s3" build flash -p /dev/ttyUSB1
   python3 stream_host.py --port /dev/ttyUSB1 --baud 921600 --extra-frames 1 --in test_4ch_in.wav --out out.wav

   # batch-process a directory of multi-channel WAVs
   python3 stream_host.py --port <port> --batch <wav_dir> --out_dir <out_dir>

When streaming finishes, the host script prints the average per-frame time, CPU and memory usage statistics.

Resource Consumption
--------------------

Measured with 4-channel real-audio streaming (cafe scene, weights in PSRAM):

.. list-table::
   :header-rows: 1
   :widths: 24 20 20 22 20

   * - Chip
     - Time per Frame (us / 16 ms)
     - CPU Usage (%)
     - Internal SRAM (B)
     - PSRAM (B)
   * - ESP32-P4 @ 400 MHz
     - 7225
     - 45.2
     - 79784
     - 520900
   * - ESP32-S31 @ 320 MHz
     - 10434
     - 65.2
     - 79784
     - 520900

.. note::

   - The PSRAM footprint includes the model weights (about 194 KB, loaded when the first instance is created) and runtime buffers; the internal SRAM holds the per-frame runtime state data.
   - Unit test (create/destroy loop) result: 0 B leak in 8-bit/internal/PSRAM heaps on both chips; all test cases pass.

ESP32-S3 Validation
~~~~~~~~~~~~~~~~~~~

Measured on 2026-12-21 with ESP32-S3 revision v0.1 at 240 MHz, the memory configurations shown below, ESP-IDF v6.1-beta1-685-g6a9c44fe7e7, four input channels and the post-filter enabled. The input was ``cmu_arctic_us_aew_a0001_airplane_snr_neg5db.wav`` (63378 samples). Streaming statistics exclude the initial frame and 20 warm-up frames, leaving 227 measured frames.

.. list-table::
   :header-rows: 1
   :widths: 24 18 18 18 16 16 20 20

   * - Shared weights
     - Average (us)
     - Minimum (us)
     - Maximum (us)
     - CPU (%)
     - MCPS
     - Internal heap (B)
     - PSRAM heap (B)
   * - PSRAM at 80 MHz
     - 25644.88
     - 24604
     - 25944
     - 160.28
     - 384.67
     - 79784
     - 527312
   * - Internal SRAM, PSRAM at 80 MHz
     - 24108.55
     - 23041
     - 24420
     - 150.68
     - 361.63
     - 268524
     - 338572
   * - PSRAM at 120 MHz (experimental)
     - 24376.58
     - 23326
     - 24670
     - 152.35
     - 365.65
     - 79784
     - 527312
   * - PSRAM at 120 MHz, dual-core pipeline
     - 14546.53
     - 13486
     - 14753
     - 90.92
     - 218.20
     - 91184
     - 527312

The 80 MHz PSRAM configuration measured 135.3% CPU on the Unity three-second silence test; the 120 MHz configuration measured 128.4%. The dual-core pipeline measured 72.2%. The 80 MHz and 120 MHz output PCM was sample-identical. The 120 MHz setup also uses a 120 MHz flash clock with high-performance mode enabled, as required by this IDF configuration. Octal PSRAM at 120 MHz is experimental and temperature-sensitive according to the IDF Kconfig documentation. The first model initialization retained 384 B in the 8-bit/internal heaps; later create/destroy iterations showed no growth and PSRAM leak was 0 B. The packed nsnet4 model size was 205332 B. Moving weights to internal SRAM is a library build-time option and does not change the DNSMOS result.

.. note::

   Sequential S3 processing does not meet the 16 ms real-time budget with the post-filter enabled. The dual-core pipeline reaches real-time throughput with 32 ms algorithmic latency: average and maximum real-audio frame times are below 16 ms, and the Unity CPU assertion below 85% passes. Its output PCM is sample-identical to the sequential implementation after draining the added pipeline hop.

Static footprint was measured with a minimal S3 probe application. Flash code and rodata are shown separately from the model partition; internal ``.bss`` does not include heap allocations made during instance creation.

.. list-table::
   :header-rows: 1
   :widths: 40 24 24 24

   * - Configuration
     - Flash code (B)
     - Flash rodata (B)
     - Internal ``.bss`` (B)
   * - Feature disabled
     - 64632
     - 37744
     - 2712
   * - Enabled, no instance created
     - 125276
     - 50012
     - 2744
   * - Instance created
     - 129016
     - 51620
     - 2792

Cross-chip DNSMOS Validation
----------------------------

The same WAV and default settings were run twice on ESP32-S3 and ESP32-P4. Outputs were repeatable within each target, and the official ``sig_bak_ovr`` model was used for scoring. Relative difference is ``100 × abs(S3 − P4) / abs(P4)``. Both runs produced the following scores and passed the exclusive 2% limit for every metric. The esp-emu 1.5.0 S3 run produced the same three scores as the physical S3.

.. list-table::
   :header-rows: 1
   :widths: 20 24 24 24

   * - Metric
     - ESP32-P4
     - ESP32-S3
     - Relative difference
   * - SIG
     - 3.387408
     - 3.368660
     - 0.5535%
   * - BAK
     - 4.083605
     - 4.088596
     - 0.1222%
   * - OVL
     - 2.932685
     - 2.919172
     - 0.4608%

To reproduce the comparison, use ``examples/nn_beamforming_v2/compare_dnsmos.py`` with the P4 WAV as reference, the S3 WAV as candidate, and the official ONNX model via ``--model``.
