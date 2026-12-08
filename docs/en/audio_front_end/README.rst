Audio Front-end Framework
=========================

:link_to_translation:`zh_CN:[中文]`

Overview
--------

The Audio Front End (AFE) framework processes multi-channel microphone and playback-reference audio for wake-word detection, speech recognition, and voice communication on Espressif chips.

Choose an AFE path by **input microphone count** and **desired output topology**:

- **MISO pipeline** (recommended): 1-4 microphones, **single** output. NS/AGC reads the first channel after AEC. BSS and WakeNet use the multi-channel path.
- **MIMO pipeline** (experimental): VADnet selects channels, those channels are summed, and NS plus the output are single-channel. Still under validation.

AEC, BSS, WakeNet, NS, AGC, and VAD are stages inside those pipelines. The diagram below shows only module order.

.. note::

   Prefer ``AFE_TYPE_FD`` (full duplex) or ``AFE_TYPE_FAR_FIELD`` (multi-mic far field) when creating a configuration.
   ``AFE_TYPE_SR``, ``AFE_TYPE_VC``, and ``AFE_TYPE_VC_8K`` still work in this release but will be removed in V3.1.
   Selecting them prints a warning and you should migrate to ``AFE_TYPE_FD``.


Choose a Pipeline
-----------------

.. list-table::
   :widths: 18 18 22 22 20
   :header-rows: 1

   * - Pipeline
     - Mic count
     - Output
     - Typical ``afe_type``
     - Status
   * - MISO
     - 1–4
     - 1 channel
     - ``AFE_TYPE_FD`` or ``AFE_TYPE_FAR_FIELD``
     - Stable (default)
   * - MIMO
     - 2-4
     - 1 channel after VADnet sum
     - TBD / experimental API
     - Experimental


Far-Field Mode
--------------

``AFE_TYPE_FAR_FIELD`` is the far-field mode for two or more microphones. It keeps the FD pipeline and changes the front of that path:

- The FD AEC is replaced by the DR AEC, which cancels echo and reverberation together.
- A dereverberation stage is enabled on that path.

Use it when the talker is far from the array and room reverberation hurts wake-word or command recognition. Create the config with ``afe_config_init_with_layout()`` so beamforming and DOA have the array geometry. Keep ``AFE_TYPE_FD`` for near-field and general full-duplex products.


Building Blocks
---------------

Modules are stages inside a pipeline. Enable or disable them through ``afe_config_t``.

.. list-table::
   :widths: 22 78
   :header-rows: 1

   * - Module
     - Role
   * - AEC
     - Cancel loudspeaker echo using the playback reference channel(s).
   * - BSS
     - Separate multi-mic mixtures into source-like channels (2–4 mics).
   * - NS
     - Suppress residual noise on a mono stream (NSNet or WebRTC NS).
   * - VAD / VADnet
     - Detect speech activity; on MIMO it also drives channel selection.
   * - AGC
     - Normalize output level (often paired with WebRTC).
   * - WakeNet
     - Detect wake words on the fetch-side audio.
   * - DOA (optional)
     - Estimate direction of arrival when microphone coordinates are provided.


Pipeline Data Flow
------------------

Arrow labels are single-channel or multi-channel. Shaded regions are the feed task and the fetch task.

MISO Pipeline
^^^^^^^^^^^^^

.. figure:: ../../_static/afe_miso_pipeline.svg
   :alt: MISO pipeline data flow
   :align: center
   :width: 100%

   MISO data flow. NS/AGC reads the first channel after AEC.

MISO is the default path and returns one channel in ``result->data``.
BSS runs only for 2-4 microphones. WakeNet reports wake state and does not feed the output audio.

MIMO Pipeline
^^^^^^^^^^^^^

.. figure:: ../../_static/afe_mimo_pipeline.svg
   :alt: MIMO pipeline data flow
   :align: center
   :width: 100%

   MIMO data flow. Selected channels are summed before NS.

.. warning::

   MIMO is experimental. Channel-selection rules may change. Prefer MISO until this path is validated.

VADnet selects active channels. Those channels are summed, then NS and ``result->data`` are single-channel.


Input Format Definition
-----------------------

``input_format`` describes the interleaved feed layout. Each character is one channel slot.

``X`` and ``N`` are different because the microphone **layout** must stay aligned with the physical array:

- ``N`` means this slot has **no microphone** (an unused codec channel or a spare hardware slot). It does not take a coordinate.
- ``X`` means a microphone **is mounted**, but AFE must not use its audio. It still takes one ``mic_coord`` entry, in the same order as the ``M`` slots, so later microphones do not shift in the geometry used by beamforming and DOA.

+-----------+---------------------------+------------------+
| Character | Audio                     | ``mic_coord``    |
+===========+===========================+==================+
| ``M``     | Active microphone, fed    | one entry        |
|           | into AFE                  |                  |
+-----------+---------------------------+------------------+
| ``X``     | Physical microphone,      | one entry,       |
|           | audio skipped             | kept for layout  |
+-----------+---------------------------+------------------+
| ``R``     | Playback reference        | none             |
+-----------+---------------------------+------------------+
| ``N``     | No microphone on this     | none             |
|           | slot                      |                  |
+-----------+---------------------------+------------------+

**Examples:**

- ``"MR"`` — 1 active mic + reference. One coordinate.
- ``"MMR"`` — 2 active mics + reference. Two coordinates.
- ``"MMNR"`` — 2 active mics, one non-mic slot, reference. ``N`` does not take a coordinate, so there are still two coordinates.
- ``"MXMXR"`` — 4-mic board with the 2nd and 4th microphones masked. ``mic_coord`` has **four** entries, in ``M``/``X`` order. AFE uses only the two ``M`` channels and their coordinates (entry 0 and entry 2).

.. note::

   Feed data must be **channel-interleaved**, 16-bit PCM (typically 16 kHz).


.. _microphone-layout:

Microphone Layout
-----------------

New configurations should pass both the channel string and the array geometry through ``afe_config_init_with_layout()``. That call copies the active-microphone coordinates into the AFE config and, when multi-mic speech enhancement is enabled, turns on DOA (``AFE_SE_BSS_WITH_DOA``). Beamforming and DOA both need this geometry.

``afe_config_init()`` only parses ``input_format`` and leaves ``mic_coord`` empty. Use it only when direction and beamforming are not required. ``afe_set_input_layout()`` can attach a layout to an existing config.

Coordinates follow ``esp_mic_layout.h``:

- Right-handed Cartesian coordinates, in meters. Put the array center at the origin.
- ``x``: left to right. ``+x`` is 0 degrees.
- ``y``: 90 degrees counter-clockwise from ``+x`` when looking down from ``+z``.
- ``z``: bottom to top. A flat array uses ``z = 0``.
- Azimuth increases from ``+x`` toward ``+y``. 0 degrees and 360 degrees are the same direction. DOA and a beamformer ``loc_phi`` use this angle.
- One ``PlaneCoord`` per ``M`` and ``X``, in that order. ``R`` and ``N`` are skipped.
- ``mic_coord[i]`` is the microphone that produces active channel ``i``. Swapping two audio channels requires swapping the same two coordinates. DOA and the beamformer must use this same array and the same channel order.

Top view, looking down from ``+z``:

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

A 4-microphone cross, 0.05 m from the origin. ``"MXMXR"`` masks the ``+y`` and ``-y`` microphones, but those coordinates stay in the array:

.. code-block:: c

    /* +x 0 deg, +y 90 deg, -x 180 deg, -y 270 deg */
    static const PlaneCoord mic_coord[] = {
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

AFE keeps the two active microphones. Their coordinates are entry 0 (``+x``) and entry 2 (``-x``).


AFE Type Selection
------------------

.. list-table::
   :widths: 28 52 20
   :header-rows: 1

   * - Type
     - Use
     - Status
   * - ``AFE_TYPE_FD``
     - Full-duplex single or multi-mic with nonlinear processing as configured
     - Recommended
   * - ``AFE_TYPE_FAR_FIELD``
     - FD pipeline with DR AEC and dereverberation, for far-field recognition
     - Recommended for 2+ mics
   * - ``AFE_TYPE_SR``
     - Legacy speech-recognition defaults
     - Deprecated in V3.1
   * - ``AFE_TYPE_VC``
     - Legacy 16 kHz voice-communication defaults
     - Deprecated in V3.1
   * - ``AFE_TYPE_VC_8K``
     - Legacy 8 kHz voice-communication defaults
     - Deprecated in V3.1


AFE API Usage
-------------

Select required models under ``menuconfig`` → ``ESP Speech Recognition`` (WakeNet, VAD, NS, and so on), then follow the steps below.

Reference implementations: :project_file:`test_apps/esp-sr-afe/main/test_afe.cpp` and `esp-skainet/examples <https://github.com/espressif/esp-skainet/tree/master/examples>`__.

Step 1: Initialize AFE Configuration
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

Prefer ``afe_config_init_with_layout()`` so the microphone geometry is available for beamforming and DOA. See :ref:`Microphone Layout <microphone-layout>` above for the ``M`` / ``X`` coordinate rule.

.. code-block:: c

    srmodel_list_t *models = esp_srmodel_init("model");
    /* +x 0 deg, +y 90 deg, -x 180 deg, -y 270 deg */
    static const PlaneCoord mic_coord[] = {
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

- ``input_format``: channel arrangement. One ``mic_coord`` entry for each ``M`` and ``X``.
- ``models``: model list from the model partition / Kconfig.
- ``afe_type``: prefer ``AFE_TYPE_FD`` or ``AFE_TYPE_FAR_FIELD``.
- ``afe_mode``: ``AFE_MODE_LOW_COST`` or ``AFE_MODE_HIGH_PERF``.

``afe_config_init()`` is the format-only fallback and does not set coordinates:

.. code-block:: c

    afe_config_t *afe_config = afe_config_init("MMR", models, AFE_TYPE_FD, AFE_MODE_HIGH_PERF);

Step 2: Create AFE Instance
^^^^^^^^^^^^^^^^^^^^^^^^^^^

.. code-block:: c

    const esp_afe_sr_iface_t *afe_handle = esp_afe_handle_from_config(afe_config);
    esp_afe_sr_data_t *afe_data = afe_handle->create_from_config(afe_config);

``esp_afe_handle_from_config()`` selects the concrete MISO implementation from ``afe_config`` (single-mic vs multi-mic internals).

Step 3: Feed Audio Data
^^^^^^^^^^^^^^^^^^^^^^^

.. code-block:: c

    int feed_chunksize = afe_handle->get_feed_chunksize(afe_data);
    int feed_nch = afe_handle->get_feed_channel_num(afe_data);
    int16_t *feed_buff = (int16_t *) malloc(feed_chunksize * feed_nch * sizeof(int16_t));
    afe_handle->feed(afe_data, feed_buff);

- ``feed_chunksize``: samples **per channel** per feed call.
- ``feed_nch``: total interleaved channels matching the layout.
- ``feed_buff``: channel-interleaved int16 PCM.

Step 4: Fetch Processed Audio
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

.. code-block:: c

    afe_fetch_result_t *result = afe_handle->fetch(afe_data);
    int16_t *processed_audio = result->data;          /* primary output */
    vad_state_t vad_state = result->vad_state;
    wakenet_state_t wakeup_state = result->wakeup_state;

    if (result->vad_cache_size > 0) {
        int16_t *vad_cache = result->vad_cache;       /* prepend if you stitch utterances */
    }

    /* Experimental / advanced: multi-channel raw output when provided by the pipeline */
    if (result->raw_data && result->raw_data_channels > 0) {
        int16_t *raw = result->raw_data;
    }

Bounded wait:

.. code-block:: c

    afe_fetch_result_t *result = afe_handle->fetch_with_delay(afe_data, 100 / portTICK_PERIOD_MS);

Fetch result fields most applications use:

.. list-table::
   :widths: 30 70
   :header-rows: 1

   * - Field
     - Meaning
   * - ``data`` / ``data_size``
     - Primary PCM payload (mono for MISO).
   * - ``vad_state``
     - Speech / silence for the output path.
   * - ``vad_cache`` / ``vad_cache_size``
     - Optional audio to prepend after a speech onset cut.
   * - ``wakeup_state`` / ``wake_word_index``
     - WakeNet detection state.
   * - ``trigger_channel_id``
     - Channel index associated with the wake / output decision.
   * - ``doa``
     - Optional direction-of-arrival entries.
   * - ``raw_data`` / ``raw_data_channels``
     - Multi-channel raw output when the pipeline exposes it (MIMO-oriented).


AFE Basic Example
-----------------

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
           /* res->data, res->data_size, res->vad_state, res->wakeup_state, ... */
       }

       afe_handle->destroy(afe_data);
       vTaskDelete(NULL);
   }

   void create_afe_task(srmodel_list_t *models)
   {
       /* Two microphones on the x axis: +x is 0 deg, -x is 180 deg. */
       static const PlaneCoord mic_coord[] = {
           { 0.02f, 0.0f, 0.0f},
           {-0.02f, 0.0f, 0.0f},
       };
       afe_input_layout_t layout = {
           .input_format = "MMR",
           .mic_coord = mic_coord,
       };
       afe_config_t *afe_config = afe_config_init_with_layout(&layout, models, AFE_TYPE_FD, AFE_MODE_HIGH_PERF);
       afe_handle = esp_afe_handle_from_config(afe_config);
       esp_afe_sr_data_t *afe_data = afe_handle->create_from_config(afe_config);
       afe_config_free(afe_config);

       xTaskCreatePinnedToCore(&feed_task, "feed", 8 * 1024, (void *)afe_data, 5, NULL, 0);
       xTaskCreatePinnedToCore(&fetch_task, "detect", 4 * 1024, (void *)afe_data, 5, NULL, 1);
   }


Typical Application Mapping
---------------------------

Legacy overview figures for speech recognition and voice communication remain useful as product examples.
Map them onto the pipelines above:

- **Wake word + command / ASR on a speaker product** → MISO (1–4 mics), ``AFE_TYPE_FD``, WakeNet on, consume ``result->data``.
- **Far-field multi-mic voice UI** → MISO with ``AFE_TYPE_FAR_FIELD`` defaults, coordinates via layout API.
- **Keep separated talkers / debug multi-source** → experimental MIMO; do not treat as production default yet.

.. figure:: ../../_static/AFE_SR_overview.png
   :alt: Speech recognition style product flow

.. figure:: ../../_static/AFE_VOIP_overview.png
   :alt: Voice communication style product flow


