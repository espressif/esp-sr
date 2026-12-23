Audio Front-end Framework
=========================

:link_to_translation:`zh_CN:[中文]`

Overview
--------

The Audio Front End (AFE) processes multi-channel microphone signals and a playback reference for wake-word detection, speech recognition, and voice communication.

Choose the algorithm path with ``afe_type``. Recommended types:

- ``AFE_TYPE_FD``: near-field full duplex (one or more microphones, single-channel output)
- ``AFE_TYPE_FAR_FIELD``: multi-microphone far field (MISO, single-channel output)
- ``AFE_TYPE_MIMO``: multi-microphone MIMO (optional single-channel mix, plus multi-channel separated sources)

.. note::

   ``AFE_TYPE_SR``, ``AFE_TYPE_VC``, and ``AFE_TYPE_VC_8K`` still work in this release, but they will be removed in V3.1.
   Selecting them prints a warning. Migrate to ``AFE_TYPE_FD``.


AFE Types and Algorithm Pipelines
---------------------------------

Each ``afe_type`` selects one fixed algorithm pipeline. The table is the choice. The sections below give the module order for each type.

.. list-table::
   :widths: 22 14 18 28 18
   :header-rows: 1

   * - ``afe_type``
     - Microphones
     - Implementation
     - Output
     - Status
   * - ``AFE_TYPE_FD``
     - 1-4
     - 1-mic or MISO
     - ``result->data``, 1 channel
     - Recommended (near-field full duplex)
   * - ``AFE_TYPE_FAR_FIELD``
     - 2-4
     - MISO
     - ``result->data``, 1 channel
     - Recommended (far field)
   * - ``AFE_TYPE_MIMO``
     - 2-4
     - MIMO
     - ``result->data`` mixed to 1 channel; ``channels[]`` / ``raw_data`` multi-channel
     - Available
   * - ``AFE_TYPE_SR`` / ``VC`` / ``VC_8K``
     - —
     - Legacy defaults
     - —
     - Removed in V3.1


Building Blocks
^^^^^^^^^^^^^^^

Enable or disable each module through ``afe_config_t``. ``afe_type`` decides which modules actually run.

.. list-table::
   :widths: 22 78
   :header-rows: 1

   * - Module
     - Role
   * - AEC / DR AEC
     - Cancel loudspeaker echo with the playback reference. DR AEC also removes reverberation, and is used for far field and MIMO (MIMO only supports DR AEC).
   * - BSS
     - Separate a 2-4 microphone mixture into channels that are closer to each source.
   * - DOA
     - Estimate the azimuth of each separated channel. Enabled by default for MIMO. Not enabled for FAR_FIELD (MISO).
   * - NS
     - Suppress residual noise on one channel (NSNet or WebRTC NS).
   * - VAD / VADNet
     - Detect speech activity. On MIMO this feeds the Mixer, and VADNet is required.
   * - AGC
     - Adjust the output level.
   * - WakeNet
     - Detect wake words. MIMO can also report wake state per channel.
   * - Mixer
     - Mix channels into one output using a VAD or WakeNet rule.


AFE_TYPE_FD
^^^^^^^^^^^

Near-field full duplex for **one or more microphones** (1-4). The default AEC is FD mode and includes nonlinear processing. ``result->data`` is always one channel.

**Pipeline:**

.. figure:: ../../_static/afe_fd_pipeline.svg
   :alt: AFE_TYPE_FD pipeline data flow
   :align: center
   :width: 100%

   ``AFE_TYPE_FD`` data flow. The dashed BSS block runs only for 2-4 microphones.

Use it for a near-field speaker, or for full-duplex calls and wake-up with playback. If the talker is far from the array and reverberation is strong, use ``AFE_TYPE_FAR_FIELD``. If you need separated sources and per-channel information, use ``AFE_TYPE_MIMO``.


AFE_TYPE_FAR_FIELD
^^^^^^^^^^^^^^^^^^

Far field for **2-4 microphones**, on the MISO pipeline. Compared with near-field FD, the front end uses DR AEC (echo cancellation plus dereverberation) and enables BSS. ``result->data`` is always one channel.

**Pipeline:**

.. figure:: ../../_static/afe_far_field_pipeline.svg
   :alt: AFE_TYPE_FAR_FIELD pipeline data flow
   :align: center
   :width: 100%

   ``AFE_TYPE_FAR_FIELD`` data flow. BSS runs for 2-4 microphones. WakeNet does not replace the output audio.

Use it when the talker is far from the array and room reverberation hurts wake-word or command recognition. Create the configuration with ``afe_config_init_with_layout()`` so beamforming and related modules receive the array geometry. BSS on this path does **not** fill ``result->channels``.

.. note::

   Under ``AFE_TYPE_FAR_FIELD``, enabling ``AECNET1`` (``CONFIG_SR_AECN_AECNET1`` / ``AEC_MODE_AECNET1``) is recommended. When the ``aecnet1`` model is packed and loaded, ``afe_config_init()`` automatically selects ``AEC_MODE_AECNET1``. Without ``AECNET1`` (using linear DR AEC alone), some residual linear echo may remain. In addition, ``AECNET1`` has built-in noise suppression capability, so there is no need to enable ``NSNet`` (or additional NS) simultaneously—set ``afe_config->ns_init = false`` when using ``AECNET1``.


AFE_TYPE_MIMO
^^^^^^^^^^^^^

For **2-4 microphones**. Compute cost is higher than FAR_FIELD. Feed uses linear DR AEC and BSS with DOA. Fetch is WakeNet → VADNet → Mixer → optional NS → output.

VADNet is required (``vad_init`` and ``vad_model_name``). Creation fails without it.

.. note::

   ``AFE_TYPE_MIMO`` only supports DR AEC (``AEC_MODE_DR_LOW_COST`` and ``AEC_MODE_DR_HIGH_PERF``) and always runs linear AEC (``aec_linear_process()``) in the feed stage. If any other ``aec_mode`` is configured while ``aec_init`` is enabled, initialization logs a warning and automatically switches it to DR AEC (``AEC_MODE_DR_HIGH_PERF`` for ``AFE_MODE_HIGH_PERF``, or ``AEC_MODE_DR_LOW_COST`` otherwise).

**Pipeline:**

.. figure:: ../../_static/afe_mimo_pipeline.svg
   :alt: AFE_TYPE_MIMO pipeline data flow
   :align: center
   :width: 100%

   ``AFE_TYPE_MIMO`` data flow. The Mixer produces one channel. ``channels[]`` keeps each separated source.

Choose the Mixer rule with ``afe_config->mixer``:

- ``AFE_MIXER_MODE_VAD``: use VAD only, and mix every channel whose VAD state is speech.
- ``AFE_MIXER_MODE_WW_VAD``: use VAD and WakeNet together to choose channels.

When WakeNet is enabled, the default is ``AFE_MIXER_MODE_WW_VAD``. Otherwise it falls back to ``AFE_MIXER_MODE_VAD``.

Multi-channel Output and ``afe_channel_t``
""""""""""""""""""""""""""""""""""""""""""

Besides the mixed single channel, MIMO also provides the data and information of **each separated source** (not the raw microphone waveform). Use them as needed:

.. list-table::
   :widths: 32 68
   :header-rows: 1

   * - Field
     - Meaning
   * - ``result->data``
     - Single-channel PCM after the Mixer (primary output)
   * - ``result->raw_data``
     - Planar PCM of the separated channels: ``ch0[N] | ch1[N] | ...``
   * - ``result->channel_num``
     - Number of channels in ``raw_data`` (number of separated sources)
   * - ``result->channels``
     - ``afe_channel_t`` array, one entry per ``raw_data`` channel. ``NULL`` when the type is not MIMO

Each ``afe_channel_t`` describes one separated source:

.. list-table::
   :widths: 28 72
   :header-rows: 1

   * - Member
     - Meaning
   * - ``channel_data``
     - Read-only PCM of this channel. It points at the matching plane in ``raw_data``.
   * - ``doa_degrees`` / ``doa_conf``
     - Azimuth in ``[0, 360)``. Invalid azimuth is ``-1.0f``. ``doa_conf`` is the confidence, and its maximum is ``1.0``.
   * - ``vad_state``
     - Speech or silence state of this channel
   * - ``wakeup_state``
     - WakeNet state of this channel
   * - ``selected``
     - Whether the Mixer mixed this channel into ``result->data`` for the current frame

Example:

.. code-block:: c

    afe_fetch_result_t *result = afe_handle->fetch(afe_data);

    /* Mixed single channel. Pass it to ASR. */
    int16_t *mixed = result->data;

    /* Separated sources: direction, VAD, wake state, and whether the channel was mixed. */
    if (result->channels && result->channel_num > 0) {
        for (int i = 0; i < result->channel_num; i++) {
            afe_channel_t *ch = &result->channels[i];
            /* ch->channel_data, ch->doa_degrees, ch->vad_state,
               ch->wakeup_state, ch->selected */
        }
    }


Usage and Configuration
-----------------------

In ``menuconfig`` → ``ESP Speech Recognition``, select the models you need (WakeNet, VAD, NS, and others), then call the API as follows.

Reference implementations: :project_file:`test_apps/esp-sr-afe/main/test_afe.cpp` and `esp-skainet/examples <https://github.com/espressif/esp-skainet/tree/master/examples>`__.


Input Format
^^^^^^^^^^^^

``input_format`` describes the interleaved input. Each character is one slot.

``X`` and ``N`` differ because the microphone **layout** must stay aligned with the physical array:

- ``N`` means this slot has **no microphone** (an unused codec channel or an empty hardware slot). It does not take a coordinate.
- ``X`` means a microphone **is mounted**, but AFE does not use its audio. It still takes one ``mic_coord`` entry, in the same order as ``M``, so later microphones do not shift in the geometry used by beamforming and DOA.

.. list-table::
   :widths: 18 46 36
   :header-rows: 1

   * - Character
     - Audio
     - ``mic_coord``
   * - ``M``
     - Active microphone, fed into AFE
     - One entry
   * - ``X``
     - Physical microphone present, audio skipped
     - One entry, kept for layout
   * - ``R``
     - Playback reference
     - None
   * - ``N``
     - No microphone in this slot
     - None

**Examples:**

- ``"MR"``: 1 active microphone + reference. 1 coordinate.
- ``"MMR"``: 2 active microphones + reference. 2 coordinates.
- ``"MMNR"``: 2 active microphones, 1 non-microphone slot, and a reference. ``N`` takes no coordinate, so there are still 2 coordinates.
- ``"MXMXR"``: a 4-microphone board with microphone 2 and microphone 4 masked. ``mic_coord`` has **four** entries in ``M`` / ``X`` order. AFE uses only the two ``M`` channels and their coordinates (entry 0 and entry 2).

.. note::

   The input must be **interleaved** 16-bit PCM (usually 16 kHz).


.. _microphone-layout:

Microphone Layout
^^^^^^^^^^^^^^^^^

New configurations should pass the channel string and the array geometry together through ``afe_config_init_with_layout()``. That call writes the coordinates of the active microphones into the AFE configuration. Beamforming and DOA both need this geometry. MIMO enables BSS DOA.

``afe_config_init()`` only parses ``input_format``. ``mic_coord`` stays empty. Use it only when direction and beamforming are not required. ``afe_set_input_layout()`` can add a layout to an existing configuration.

Coordinates follow ``esp_mic_layout.h``:

- Right-handed Cartesian coordinates, in meters. Place the array center at the origin.
- ``x``: left to right. ``+x`` is 0 degrees.
- ``y``: looking down from ``+z``, ``+y`` is 90 degrees counterclockwise from ``+x``.
- ``z``: bottom to top. A planar array has ``z`` equal to 0.
- Azimuth increases from ``+x`` toward ``+y``. 0 degrees and 360 degrees are the same direction. ``doa_degrees`` uses this angle.
- Each ``M`` and ``X`` takes one ``plane_coord_t``, in that order. ``R`` and ``N`` are skipped.
- ``mic_coord[i]`` is the microphone that produces active channel ``i``. If you swap two audio channels, swap their coordinates as well.

Looking down from ``+z``:

.. code-block:: text

                         +y
                       90 deg
                         |
                         |
           180 deg  -x --+-- +x  0 deg
                         |
                         |
                      270 deg
                         -y

A four-microphone cross, 0.05 m from the origin. ``"MXMXR"`` masks the microphones on ``+y`` and ``-y``, but those two coordinates must stay in the array:

.. code-block:: c

    /* +x 0 deg, +y 90 deg, -x 180 deg, -y 270 deg */
    static const plane_coord_t mic_coord[] = {
        { 0.05f,  0.00f, 0.0f}, /* M */
        { 0.00f,  0.05f, 0.0f}, /* X */
        {-0.05f,  0.00f, 0.0f}, /* M */
        { 0.00f, -0.05f, 0.0f}, /* X */
    };
    afe_input_layout_t layout = {
        .input_format = "MXMXR",
        .mic_coord = mic_coord,
    };
    afe_config_t *afe_config = afe_config_init_with_layout(&layout, models, AFE_TYPE_FAR_FIELD, AFE_MODE_HIGH_PERF);

AFE keeps two active microphones. Their coordinates are entry 0 (``+x``) and entry 2 (``-x``).


Step 1: Initialize the Configuration
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

Prefer ``afe_config_init_with_layout()`` so beamforming and DOA receive the microphone geometry. See :ref:`Microphone Layout <microphone-layout>` for the ``M`` / ``X`` coordinate rules.

.. code-block:: c

    srmodel_list_t *models = esp_srmodel_init("model");
    /* +x 0 deg, +y 90 deg, -x 180 deg, -y 270 deg */
    static const plane_coord_t mic_coord[] = {
        { 0.05f,  0.00f, 0.0f},
        { 0.00f,  0.05f, 0.0f},
        {-0.05f,  0.00f, 0.0f},
        { 0.00f, -0.05f, 0.0f},
    };
    afe_input_layout_t layout = {
        .input_format = "MMMMR",
        .mic_coord = mic_coord,
    };
    afe_config_t *afe_config = afe_config_init_with_layout(&layout, models, AFE_TYPE_FAR_FIELD, AFE_MODE_HIGH_PERF);

- ``input_format``: channel order. Each ``M`` and ``X`` takes one ``mic_coord`` entry.
- ``models``: model list from the model partition or Kconfig.
- ``afe_type``: ``AFE_TYPE_FD``, ``AFE_TYPE_FAR_FIELD``, or ``AFE_TYPE_MIMO``.
- ``afe_mode``: ``AFE_MODE_LOW_COST`` or ``AFE_MODE_HIGH_PERF``.

``afe_config_init()`` only parses the format and does not set coordinates:

.. code-block:: c

    afe_config_t *afe_config = afe_config_init("MR", models, AFE_TYPE_FD, AFE_MODE_HIGH_PERF);

MIMO example (VADNet is required; change ``mixer`` when needed):

.. code-block:: c

    afe_config_t *afe_config = afe_config_init_with_layout(&layout, models, AFE_TYPE_MIMO, AFE_MODE_HIGH_PERF);
    /* Default is AFE_MIXER_MODE_WW_VAD when WakeNet is enabled */
    afe_config->mixer = AFE_MIXER_MODE_WW_VAD;


Step 2: Create the Instance
^^^^^^^^^^^^^^^^^^^^^^^^^^^^

.. code-block:: c

    const esp_afe_sr_iface_t *afe_handle = esp_afe_handle_from_config(afe_config);
    esp_afe_sr_data_t *afe_data = afe_handle->create_from_config(afe_config);

``esp_afe_handle_from_config()`` selects the implementation from the configuration:

- ``AFE_TYPE_MIMO`` → MIMO
- One microphone → 1-mic
- Other multi-microphone configurations → MISO (FAR_FIELD)


Step 3: Feed Audio
^^^^^^^^^^^^^^^^^^

.. code-block:: c

    int feed_chunksize = afe_handle->get_feed_chunksize(afe_data);
    int feed_nch = afe_handle->get_feed_channel_num(afe_data);
    int16_t *feed_buff = (int16_t *) malloc(feed_chunksize * feed_nch * sizeof(int16_t));
    afe_handle->feed(afe_data, feed_buff);

- ``feed_chunksize``: number of samples **per channel** for each ``feed``.
- ``feed_nch``: total number of interleaved channels, matching the layout.
- ``feed_buff``: interleaved int16 PCM.


Step 4: Fetch the Result
^^^^^^^^^^^^^^^^^^^^^^^^^

.. code-block:: c

    afe_fetch_result_t *result = afe_handle->fetch(afe_data);
    int16_t *processed_audio = result->data;          /* primary output (1 channel) */
    vad_state_t vad_state = result->vad_state;
    wakenet_state_t wakeup_state = result->wakeup_state;

    if (result->vad_cache_size > 0) {
        int16_t *vad_cache = result->vad_cache;       /* prepend when stitching an utterance */
    }

    /* MIMO: read each separated source and its direction */
    if (result->channels && result->channel_num > 0) {
        for (int i = 0; i < result->channel_num; i++) {
            afe_channel_t *ch = &result->channels[i];
            (void)ch;
        }
    }

Limit the wait:

.. code-block:: c

    afe_fetch_result_t *result = afe_handle->fetch_with_delay(afe_data, 100 / portTICK_PERIOD_MS);

Fields applications usually read:

.. list-table::
   :widths: 30 70
   :header-rows: 1

   * - Field
     - Meaning
   * - ``data`` / ``data_size``
     - Primary PCM. One channel for every type (the Mixer output for MIMO).
   * - ``vad_state``
     - Speech or silence state on the output path.
   * - ``vad_cache`` / ``vad_cache_size``
     - Audio to prepend when the start of speech was cut off.
   * - ``wakeup_state`` / ``wake_word_index``
     - WakeNet detection state.
   * - ``trigger_channel_id``
     - Channel index related to the wake-up or output decision.
   * - ``raw_data`` / ``channel_num``
     - Planar multi-channel PCM after separation (multi-microphone paths).
   * - ``channels``
     - ``afe_channel_t`` array for MIMO. ``NULL`` for FD and FAR_FIELD.


Basic Example
^^^^^^^^^^^^^

.. code-block:: c

   #include "esp_afe_sr_iface.h"
   #include "esp_afe_config.h"

   static const esp_afe_sr_iface_t *afe_handle = NULL;

   void feed_task(void *arg)
   {
       esp_afe_sr_data_t *afe_data = arg;
       int audio_chunksize = afe_handle->get_feed_chunksize(afe_data);
       int feed_channel = afe_handle->get_feed_channel_num(afe_data);
       int16_t *buff = malloc(audio_chunksize * sizeof(int16_t) * feed_channel);

       while (1) {
           read_data_from_i2s_or_file(buff, ...);
           afe_handle->feed(afe_data, buff);
       }

       free(buff);
       vTaskDelete(NULL);
   }

   void fetch_task(void *arg)
   {
       esp_afe_sr_data_t *afe_data = arg;

       while (1) {
           afe_fetch_result_t *res = afe_handle->fetch(afe_data);
           if (!res || res->ret_value == ESP_FAIL) {
               break;
           }
           /* res->data, res->channels, res->vad_state, res->wakeup_state, ... */
       }

       afe_handle->destroy(afe_data);
       vTaskDelete(NULL);
   }

   void create_afe_task(srmodel_list_t *models)
   {
       /* Two microphones on the x axis: +x is 0 degrees, -x is 180 degrees. */
       static const plane_coord_t mic_coord[] = {
           { 0.02f, 0.0f, 0.0f},
           {-0.02f, 0.0f, 0.0f},
       };
       afe_input_layout_t layout = {
           .input_format = "MMR",
           .mic_coord = mic_coord,
       };
       afe_config_t *afe_config = afe_config_init_with_layout(&layout, models, AFE_TYPE_FAR_FIELD, AFE_MODE_HIGH_PERF);
       afe_handle = esp_afe_handle_from_config(afe_config);
       esp_afe_sr_data_t *afe_data = afe_handle->create_from_config(afe_config);
       afe_config_free(afe_config);

       xTaskCreatePinnedToCore(&feed_task, "feed", 8 * 1024, (void *)afe_data, 5, NULL, 0);
       xTaskCreatePinnedToCore(&fetch_task, "detect", 4 * 1024, (void *)afe_data, 5, NULL, 1);
   }


Resource Usage
--------------

**Test method and configuration:**

- Mode is ``AFE_MODE_HIGH_PERF``. Other switches stay at the ``afe_config_init()`` defaults unless noted below.
- Input formats are ``MR``, ``MMR``, ``MMMR``, and ``MMMMR``. Microphones sit on the x axis, 0.035 m apart.
- Models are WakeNet10 ``hiesp`` and VADNet1 medium (plus ``aecnet1`` for ``FAR_FIELD (AECNET1)``).
- ``AFE_TYPE_FD`` and ``AFE_TYPE_MIMO`` enable WakeNet and disable NS by default.
- ``AFE_TYPE_FAR_FIELD`` (DR AEC) disables WakeNet and enables WebRTC NS by default. SE is on when there is more than one microphone.
- ``FAR_FIELD (AECNET1)`` uses ``AFE_TYPE_FAR_FIELD`` with ``AEC_MODE_AECNET1`` (``aecnet1`` model), WakeNet disabled, and NS disabled (``ns_init = false``) because ``AECNET1`` includes built-in noise suppression and does not require enabling ``NSNet`` simultaneously. SE is on when there is more than one microphone.
- Memory is the heap taken by ``create_from_config()``. Internal RAM is separate from the rest, which is reported as PSRAM. The value is the first of three create/destroy loops.
- CPU load is processing time divided by the duration of the audio that was fed. The sample rate is 16 kHz, with 3 loops of 8 frames. Feed and fetch are timed separately. The total is their sum.
- A total above 100% means one core cannot finish inside that audio duration.
- One-microphone ``AFE_TYPE_MIMO`` fails to create. That type requires 2 to 4 microphones.
- One-microphone ``AFE_TYPE_FAR_FIELD`` turns SE off and uses the single-microphone path.

The tables below use the same configuration on three chips. ESP32-P4 runs at 400 MHz, ESP32-S31 at 320 MHz, and ESP32-S3 at 240 MHz.

The figure compares single-core CPU usage for the 16 configurations on one scale. The dashed line is 100%. A bar to the right of that line does not finish within the audio duration.

.. only:: html

   .. figure:: ../../_static/AFE_CPU_Usage_Comparison_EN.png
      :alt: CPU usage of FD, FAR_FIELD, FAR_FIELD (AECNET1), and MIMO with 1 to 4 microphones on ESP32-P4, ESP32-S31, and ESP32-S3
      :width: 100%

      CPU usage is the sum of feed and fetch time divided by the duration of the audio that was fed.

ESP32-P4
^^^^^^^^

ESP32-P4 v3.1, CPU 400 MHz.

.. list-table:: ESP32-P4, 1 to 4 microphones
   :header-rows: 1
   :widths: 22 8 15 13 11 11 11

   * - Mode
     - Mics
     - Internal RAM (KB)
     - PSRAM (KB)
     - Feed (%)
     - Fetch (%)
     - Total (%)
   * - FD
     - 1
     - 12.7
     - 967.0
     - 12.6
     - 12.4
     - 25.0
   * - FD
     - 2
     - 45.8
     - 1290.5
     - 28.6
     - 18.6
     - 47.1
   * - FD
     - 3
     - 45.9
     - 1548.5
     - 42.8
     - 21.8
     - 64.5
   * - FD
     - 4
     - 46.0
     - 1894.6
     - 61.8
     - 24.8
     - 86.6
   * - FAR_FIELD
     - 1
     - 21.4
     - 557.9
     - 5.3
     - 10.4
     - 15.6
   * - FAR_FIELD
     - 2
     - 21.5
     - 943.3
     - 20.1
     - 10.6
     - 30.7
   * - FAR_FIELD
     - 3
     - 21.5
     - 1317.0
     - 32.6
     - 10.6
     - 43.2
   * - FAR_FIELD
     - 4
     - 21.5
     - 1818.8
     - 50.6
     - 10.6
     - 61.2
   * - FAR_FIELD (AECNET1)
     - 1
     - 35.2
     - 1254.1
     - 22.2
     - 4.6
     - 26.8
   * - FAR_FIELD (AECNET1)
     - 2
     - 35.3
     - 1646.5
     - 34.6
     - 4.7
     - 39.3
   * - FAR_FIELD (AECNET1)
     - 3
     - 35.3
     - 2028.2
     - 47.6
     - 4.8
     - 52.4
   * - FAR_FIELD (AECNET1)
     - 4
     - 35.3
     - 2537.9
     - 65.7
     - 4.8
     - 70.4
   * - MIMO
     - 1
     - —
     - —
     - —
     - —
     - —
   * - MIMO
     - 2
     - 41.9
     - 1331.9
     - 19.2
     - 19.1
     - 38.3
   * - MIMO
     - 3
     - 46.6
     - 1725.8
     - 32.1
     - 25.6
     - 57.7
   * - MIMO
     - 4
     - 51.1
     - 2248.1
     - 50.8
     - 32.0
     - 82.8

ESP32-S31
^^^^^^^^^

ESP32-S31 v0.0, CPU 320 MHz.

.. list-table:: ESP32-S31, 1 to 4 microphones
   :header-rows: 1
   :widths: 22 8 15 13 11 11 11

   * - Mode
     - Mics
     - Internal RAM (KB)
     - PSRAM (KB)
     - Feed (%)
     - Fetch (%)
     - Total (%)
   * - FD
     - 1
     - 12.9
     - 964.7
     - 18.4
     - 17.4
     - 35.8
   * - FD
     - 2
     - 45.7
     - 1288.2
     - 41.6
     - 25.6
     - 67.1
   * - FD
     - 3
     - 45.8
     - 1546.2
     - 61.8
     - 29.6
     - 91.4
   * - FD
     - 4
     - 45.9
     - 1892.3
     - 88.8
     - 34.0
     - 122.8
   * - FAR_FIELD
     - 1
     - 21.4
     - 557.9
     - 9.7
     - 15.3
     - 25.0
   * - FAR_FIELD
     - 2
     - 21.5
     - 943.3
     - 27.2
     - 15.7
     - 42.9
   * - FAR_FIELD
     - 3
     - 21.5
     - 1317.0
     - 45.3
     - 15.8
     - 61.1
   * - FAR_FIELD
     - 4
     - 21.5
     - 1818.8
     - 71.4
     - 16.3
     - 87.7
   * - FAR_FIELD (AECNET1)
     - 1
     - 35.2
     - 1251.8
     - 33.1
     - 6.6
     - 39.8
   * - FAR_FIELD (AECNET1)
     - 2
     - 35.2
     - 1644.2
     - 50.5
     - 6.8
     - 57.3
   * - FAR_FIELD (AECNET1)
     - 3
     - 35.3
     - 2025.9
     - 68.4
     - 6.8
     - 75.2
   * - FAR_FIELD (AECNET1)
     - 4
     - 35.3
     - 2535.6
     - 94.9
     - 6.9
     - 101.7
   * - MIMO
     - 1
     - —
     - —
     - —
     - —
     - —
   * - MIMO
     - 2
     - 41.9
     - 1329.6
     - 26.2
     - 25.8
     - 52.0
   * - MIMO
     - 3
     - 46.6
     - 1723.5
     - 44.9
     - 34.1
     - 78.9
   * - MIMO
     - 4
     - 51.1
     - 2245.8
     - 71.8
     - 42.4
     - 114.2

ESP32-S3
^^^^^^^^

ESP32-S3 v0.1, CPU 240 MHz.

.. list-table:: ESP32-S3, 1 to 4 microphones
   :header-rows: 1
   :widths: 22 8 15 13 11 11 11

   * - Mode
     - Mics
     - Internal RAM (KB)
     - PSRAM (KB)
     - Feed (%)
     - Fetch (%)
     - Total (%)
   * - FD
     - 1
     - 46.0
     - 935.8
     - 27.5
     - 20.1
     - 47.6
   * - FD
     - 2
     - 45.8
     - 1259.3
     - 59.2
     - 30.2
     - 89.4
   * - FD
     - 3
     - 45.8
     - 1517.3
     - 89.8
     - 35.6
     - 125.5
   * - FD
     - 4
     - 46.0
     - 1863.4
     - 133.1
     - 41.3
     - 174.4
   * - FAR_FIELD
     - 1
     - 21.4
     - 557.9
     - 18.1
     - 21.7
     - 39.9
   * - FAR_FIELD
     - 2
     - 21.5
     - 943.3
     - 47.2
     - 22.9
     - 70.0
   * - FAR_FIELD
     - 3
     - 21.5
     - 1317.0
     - 77.8
     - 23.0
     - 100.8
   * - FAR_FIELD
     - 4
     - 21.5
     - 1818.8
     - 124.8
     - 23.1
     - 147.9
   * - FAR_FIELD (AECNET1)
     - 1
     - 35.1
     - 1251.8
     - 51.2
     - 7.6
     - 58.8
   * - FAR_FIELD (AECNET1)
     - 2
     - 35.2
     - 1644.2
     - 78.3
     - 7.9
     - 86.2
   * - FAR_FIELD (AECNET1)
     - 3
     - 35.2
     - 2025.9
     - 109.3
     - 8.0
     - 117.3
   * - FAR_FIELD (AECNET1)
     - 4
     - 35.2
     - 2535.6
     - 159.4
     - 8.1
     - 167.4
   * - MIMO
     - 1
     - —
     - —
     - —
     - —
     - —
   * - MIMO
     - 2
     - 41.9
     - 1300.7
     - 45.4
     - 29.4
     - 74.8
   * - MIMO
     - 3
     - 46.5
     - 1694.6
     - 77.0
     - 38.9
     - 115.9
   * - MIMO
     - 4
     - 51.1
     - 2216.9
     - 125.8
     - 48.2
     - 174.1

Typical Applications
^^^^^^^^^^^^^^^^^^^^

- **Near-field full duplex (one or more microphones)** → ``AFE_TYPE_FD``. Enable WakeNet and read ``result->data``.
- **Far-field multi-microphone voice interface** → ``AFE_TYPE_FAR_FIELD`` with ``AECNET1`` (recommended to avoid residual linear echo; disable NS with ``ns_init = false`` since ``AECNET1`` has built-in noise suppression and does not need ``NSNet``). Pass coordinates through the layout API and read ``result->data``.
- **Separated sources or per-direction processing** → ``AFE_TYPE_MIMO`` (VADNet is required). Read ``result->data`` for the main recognizer. Use ``result->channels`` / ``raw_data`` for each source's PCM, DOA, VAD, and wake information. Use ``mixer`` to choose VAD only, or VAD plus WakeNet.


Performance Test
----------------

**Test method and configuration:**

- **Platform & mode:** ESP32-P4 (400 MHz, ``AFE_MODE_HIGH_PERF``) evaluated via ``emu_test``.
- **Microphone layouts:** 4-microphone ``MMMMR`` and 2-microphone ``MMXXR`` (circular 4-mic array coordinates with the first 2 active channels selected for ``MMXXR``).
- **AFE configurations:**

  - ``FAR_FIELD (AECNET1, NS off)``: ``AFE_TYPE_FAR_FIELD`` with ``AEC_MODE_AECNET1`` (``aecnet1``), ``wakenet_init = true`` (WakeNet10 ``xiaoduxiaodu``), ``vad_init = true`` (VADNet1 medium), and ``ns_init = false``.
  - ``FAR_FIELD (AECNET1 + NSNet4)``: same as above, with default ``ns_init = true`` and ``nsnet4`` enabled.
  - ``MIMO (NS off)``: ``AFE_TYPE_MIMO`` default configuration (``AEC_MODE_DR_HIGH_PERF``, WakeNet10 ``xiaoduxiaodu``, VADNet1 medium, ``ns_init = false``, ``mixer = AFE_MIXER_MODE_WW_VAD``).

- **Test scenarios (100 wake + ASR utterances per scenario):**

  - **Silence:** quiet environment (dynamic speaker switching).
  - **Pink Noise:** single stationary pink noise interferer.
  - **News ZH:** single competing Chinese speech interferer.
  - **Pink + News ZH:** dual interferers (stationary pink noise + competing Chinese speech at 0 dB SNR).

.. only:: html

   .. figure:: ../../_static/AFE_Performance_Comparison_EN.png
      :alt: Wake word detection rate and wake-triggered ASR WER of FAR_FIELD (AECNET1) and MIMO (NS off) with 2 and 4 microphones across four noise scenarios on ESP32-P4
      :width: 100%

      Wake word detection rate (left) and wake-triggered ASR WER (right) across four noise scenarios on ESP32-P4. Entries marked ``N/A`` are masked because the output retains two competing speech sources.

Wake Word Test
^^^^^^^^^^^^^^

Wake word detection rate is measured over 100 wake-word utterances per scenario (``wakeup_state == 1``). False alarms (FA) are noted in parentheses where non-zero.

.. list-table:: Wake Word Detection Rate on ESP32-P4 (100 utterances per scenario)
   :header-rows: 1
   :widths: 30 14 14 14 14 14

   * - Mode
     - Mics (Format)
     - Silence
     - Pink Noise
     - News ZH
     - Pink + News ZH
   * - FAR_FIELD (AECNET1, NS off)
     - 4 (``MMMMR``)
     - 97.0%
     - 96.0% (1 FA)
     - 96.0%
     - 95.0%
   * - FAR_FIELD (AECNET1, NS off)
     - 2 (``MMXXR``)
     - 97.0%
     - 95.0%
     - 96.0%
     - 84.0%
   * - FAR_FIELD (AECNET1 + NSNet4)
     - 4 (``MMMMR``)
     - 97.0%
     - 96.0%
     - 97.0%
     - 96.0%
   * - FAR_FIELD (AECNET1 + NSNet4)
     - 2 (``MMXXR``)
     - 97.0%
     - 96.0%
     - 96.0%
     - 81.0%
   * - MIMO (NS off)
     - 4 (``MMMMR``)
     - 97.0%
     - 96.0% (1 FA)
     - 96.0%
     - 95.0%
   * - MIMO (NS off)
     - 2 (``MMXXR``)
     - 97.0%
     - 96.0%
     - 97.0%
     - 79.0%

ASR Test
^^^^^^^^

ASR is triggered upon wake word detection (``wakeup_state == 1``) and ends when consecutive VAD silence exceeds 2 s (``vad_state == 0``) or when the next wake word triggers. Recognition is performed using ``Qwen3-ASR-1.7B``, and character-level WER (CER) is computed over woken utterances.

.. note::

   Entries marked **N/A** are masked because the single-channel AFE output still contains two competing speech sources (target speaker mixed with interfering speech), making single-speaker ASR WER unmeasurable.

.. list-table:: Wake-Triggered ASR WER on ESP32-P4 (Qwen3-ASR-1.7B, lower is better)
   :header-rows: 1
   :widths: 30 14 14 14 14 14

   * - Mode
     - Mics (Format)
     - Silence
     - Pink Noise
     - News ZH
     - Pink + News ZH
   * - FAR_FIELD (AECNET1, NS off)
     - 4 (``MMMMR``)
     - 7.43%
     - 54.26%
     - N/A
     - N/A
   * - FAR_FIELD (AECNET1, NS off)
     - 2 (``MMXXR``)
     - 7.54%
     - 52.73%
     - N/A
     - N/A
   * - FAR_FIELD (AECNET1 + NSNet4)
     - 4 (``MMMMR``)
     - 6.22%
     - 59.05%
     - N/A
     - N/A
   * - FAR_FIELD (AECNET1 + NSNet4)
     - 2 (``MMXXR``)
     - 6.22%
     - 58.21%
     - N/A
     - N/A
   * - MIMO (NS off)
     - 4 (``MMMMR``)
     - 6.66%
     - 8.97%
     - 6.57%
     - 8.95%
   * - MIMO (NS off)
     - 2 (``MMXXR``)
     - 6.66%
     - 8.51%
     - 44.11%
     - N/A

**Key observations:**

- **4-mic MIMO (NS off)** achieves both high wake word accuracy (95%–97%) and low ASR WER (**6.57%–8.97%**) across all four scenarios, including competing Chinese speech and 0 dB dual-source interference, because 4 microphones provide enough spatial degrees of freedom to separate the target speaker from up to two interferers.
- **2-mic MIMO (NS off)** performs well in quiet (6.66% WER) and single stationary noise (8.51% WER) scenarios, degrades under dynamic competing speech (44.11% WER), and becomes underdetermined under 3 simultaneous sources (dual noise).
- **FAR_FIELD (AECNET1)** runs WakeNet across all BSS channels and maintains high 4-mic wake word accuracy (95%–97%), but its ASR output (``result->data``) comes from the single-channel NLP bypass rather than BSS, so competing speech sources remain mixed in the output regardless of whether ``NSNet4`` is enabled.