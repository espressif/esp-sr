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
   * - Full-Duplex Conversation (FD)
     - ``AEC_MODE_FD_LOW_COST``, ``AEC_MODE_FD_HIGH_PERF``
     - Linear filtering plus nonlinear residual suppression. Default choice for full-duplex dialogue.
   * - Far field (DRAEC)
     - ``AEC_MODE_DR_LOW_COST``, ``AEC_MODE_DR_HIGH_PERF``
     - Linear echo cancellation and dereverberation (without nonlinear processing) for one or more microphones. Used by ``AFE_TYPE_FAR_FIELD`` and ``AFE_TYPE_MIMO``; recommended to pair with AECNET1 or BSS.
   * - Residual echo, neural (AECNET1)
     - ``AEC_MODE_AECNET1``
     - DRAEC linear cancellation followed by a neural network that suppresses remaining echo and noise. Use when playback is loud and DRAEC alone still leaves an audible echo.
   * - Speech Recognition (SR)
     - ``AEC_MODE_SR_LOW_COST``, ``AEC_MODE_SR_HIGH_PERF``
     - Linear AEC for wake-word recognition. **No longer supported; will be removed after v3.1.** Use FD instead.
   * - Voice Communication (VC)
     - ``AEC_MODE_VOIP_LOW_COST``, ``AEC_MODE_VOIP_HIGH_PERF``
     - 8 kHz / 16 kHz call AEC. **No longer supported; will be removed after v3.1.** Use FD instead.

.. note::

   Use ``AEC_MODE_FD_LOW_COST`` for general full-duplex products.
   DR AEC (DRAEC) is a linear AEC without nonlinear processing and is not suitable for standalone use; pair it with **AECNET1** (``AFE_TYPE_FAR_FIELD``) or **BSS** (``AFE_TYPE_MIMO``).

Test Audio Resources
--------------------

The samples below use the same far-end and near-end recordings (16 kHz, mono, 16-bit PCM) to compare **FD AEC**, **DR AEC**, and **AECNET1** with no other front-end algorithms enabled.

.. note::

   **DR AEC** (``AEC_MODE_DR_LOW_COST`` / ``AEC_MODE_DR_HIGH_PERF``) is a **linear AEC** and does not include nonlinear residual echo suppression (NLP), so it is not suitable for standalone use. It is recommended to use DR AEC together with **AECNET1** (``AFE_TYPE_FAR_FIELD``) or **BSS** (``AFE_TYPE_MIMO``).

.. only:: html

   .. raw:: html

      <style>
      .aec-demo-hint {
        font-size: 0.9em;
        color: #5c6b7a;
        margin: 0 0 12px 0;
      }
      .aec-demo-list {
        display: flex;
        flex-direction: column;
        gap: 14px;
        margin: 12px 0 20px 0;
      }
      .aec-audio-card {
        border: 1px solid #d9dee5;
        border-radius: 8px;
        background: #fafbfc;
        padding: 12px 14px 10px 14px;
      }
      .aec-card-header {
        display: flex;
        flex-wrap: wrap;
        align-items: baseline;
        justify-content: space-between;
        gap: 8px;
        margin-bottom: 8px;
      }
      .aec-card-title {
        font-weight: 600;
        color: #172b4d;
        font-size: 0.98em;
      }
      .aec-card-desc {
        color: #4b5563;
        font-size: 0.88em;
        margin-left: 8px;
      }
      .aec-card-dl {
        font-size: 0.84em;
        white-space: nowrap;
      }
      .aec-spec-row {
        display: flex;
        align-items: stretch;
        gap: 6px;
      }
      .aec-spec-yaxis {
        display: flex;
        flex-direction: column;
        justify-content: space-between;
        font-family: monospace;
        font-size: 10px;
        line-height: 1;
        color: #667085;
        text-align: right;
        min-width: 34px;
        padding: 2px 0;
        user-select: none;
      }
      .aec-spec-main {
        flex: 1 1 auto;
        min-width: 0;
      }
      .aec-spec-viewport {
        position: relative;
        width: 100%;
        height: 92px;
        border-radius: 4px;
        overflow: hidden;
        cursor: pointer;
        background: #0b0712;
        user-select: none;
      }
      .aec-spec-viewport img {
        display: block;
        width: 100%;
        height: 100%;
        object-fit: fill;
        pointer-events: none;
        margin: 0 !important;
        max-width: none !important;
      }
      .aec-playhead {
        position: absolute;
        top: 0;
        bottom: 0;
        left: 0%;
        width: 2px;
        background: #38bdf8;
        box-shadow: 0 0 4px rgba(56, 189, 248, 0.95);
        pointer-events: none;
        opacity: 0;
        transform: translateX(-1px);
      }
      .aec-playhead.is-active {
        opacity: 1;
      }
      .aec-hoverline {
        position: absolute;
        top: 0;
        bottom: 0;
        left: 0%;
        width: 1px;
        border-left: 1px dashed rgba(255, 255, 255, 0.8);
        pointer-events: none;
        opacity: 0;
      }
      .aec-hover-time {
        position: absolute;
        top: 4px;
        left: 0%;
        transform: translateX(-50%);
        background: rgba(15, 23, 42, 0.85);
        color: #f8fafc;
        font-family: monospace;
        font-size: 10px;
        padding: 1px 5px;
        border-radius: 3px;
        pointer-events: none;
        opacity: 0;
        white-space: nowrap;
      }
      .aec-spec-viewport:hover .aec-hoverline,
      .aec-spec-viewport:hover .aec-hover-time {
        opacity: 1;
      }
      .aec-spec-xaxis {
        position: relative;
        height: 15px;
        margin-top: 3px;
        font-family: monospace;
        font-size: 10px;
        color: #667085;
        user-select: none;
      }
      .aec-spec-xaxis span {
        position: absolute;
        top: 0;
        transform: translateX(-50%);
      }
      .aec-spec-xaxis span:first-child {
        transform: translateX(0);
      }
      .aec-card-audio {
        width: 100%;
        height: 36px;
        margin-top: 6px;
        display: block;
      }
      </style>

      <p class="aec-demo-hint">Click anywhere on a spectrogram to seek and play. All spectrograms share the same frequency range (0–8 kHz) and magnitude scale (−95 to −20 dBFS).</p>

      <div class="aec-demo-list" id="aec-demo-list">
        <div class="aec-audio-card" data-duration="53.246">
          <div class="aec-card-header">
            <div><span class="aec-card-title">Far-end Reference</span><span class="aec-card-desc">Speaker playback reference signal (<code>aec_in_far.wav</code>)</span></div>
            <a class="aec-card-dl" href="../_static/aec_in_far.wav" download="aec_in_far.wav">Download WAV</a>
          </div>
          <div class="aec-spec-row">
            <div class="aec-spec-yaxis"><span>8 kHz</span><span>4 kHz</span><span>0 kHz</span></div>
            <div class="aec-spec-main">
              <div class="aec-spec-viewport" title="Click to seek and play">
                <img src="../_static/aec_spec_in_far.png" alt="Spectrogram of aec_in_far.wav" draggable="false" />
                <div class="aec-playhead"></div>
                <div class="aec-hoverline"></div>
                <div class="aec-hover-time">0:00.0</div>
              </div>
              <div class="aec-spec-xaxis">
                <span style="left:0%">0s</span><span style="left:18.78%">10s</span><span style="left:37.56%">20s</span><span style="left:56.34%">30s</span><span style="left:75.12%">40s</span><span style="left:93.90%">50s</span>
              </div>
            </div>
          </div>
          <audio class="aec-card-audio" controls preload="none" src="../_static/aec_in_far.wav"></audio>
        </div>

        <div class="aec-audio-card" data-duration="53.246">
          <div class="aec-card-header">
            <div><span class="aec-card-title">Near-end Microphone</span><span class="aec-card-desc">Microphone signal containing echo (<code>aec_in_near.wav</code>)</span></div>
            <a class="aec-card-dl" href="../_static/aec_in_near.wav" download="aec_in_near.wav">Download WAV</a>
          </div>
          <div class="aec-spec-row">
            <div class="aec-spec-yaxis"><span>8 kHz</span><span>4 kHz</span><span>0 kHz</span></div>
            <div class="aec-spec-main">
              <div class="aec-spec-viewport" title="Click to seek and play">
                <img src="../_static/aec_spec_in_near.png" alt="Spectrogram of aec_in_near.wav" draggable="false" />
                <div class="aec-playhead"></div>
                <div class="aec-hoverline"></div>
                <div class="aec-hover-time">0:00.0</div>
              </div>
              <div class="aec-spec-xaxis">
                <span style="left:0%">0s</span><span style="left:18.78%">10s</span><span style="left:37.56%">20s</span><span style="left:56.34%">30s</span><span style="left:75.12%">40s</span><span style="left:93.90%">50s</span>
              </div>
            </div>
          </div>
          <audio class="aec-card-audio" controls preload="none" src="../_static/aec_in_near.wav"></audio>
        </div>

        <div class="aec-audio-card" data-duration="53.216">
          <div class="aec-card-header">
            <div><span class="aec-card-title">FD AEC</span><span class="aec-card-desc">Full-duplex AEC output (<code>aec_test_fd.wav</code>)</span></div>
            <a class="aec-card-dl" href="../_static/aec_test_fd.wav" download="aec_test_fd.wav">Download WAV</a>
          </div>
          <div class="aec-spec-row">
            <div class="aec-spec-yaxis"><span>8 kHz</span><span>4 kHz</span><span>0 kHz</span></div>
            <div class="aec-spec-main">
              <div class="aec-spec-viewport" title="Click to seek and play">
                <img src="../_static/aec_spec_fd.png" alt="Spectrogram of aec_test_fd.wav" draggable="false" />
                <div class="aec-playhead"></div>
                <div class="aec-hoverline"></div>
                <div class="aec-hover-time">0:00.0</div>
              </div>
              <div class="aec-spec-xaxis">
                <span style="left:0%">0s</span><span style="left:18.79%">10s</span><span style="left:37.58%">20s</span><span style="left:56.37%">30s</span><span style="left:75.17%">40s</span><span style="left:93.96%">50s</span>
              </div>
            </div>
          </div>
          <audio class="aec-card-audio" controls preload="none" src="../_static/aec_test_fd.wav"></audio>
        </div>

        <div class="aec-audio-card" data-duration="53.216">
          <div class="aec-card-header">
            <div><span class="aec-card-title">DR AEC</span><span class="aec-card-desc">Dereverberation linear AEC output (<code>aec_test_dr.wav</code>)</span></div>
            <a class="aec-card-dl" href="../_static/aec_test_dr.wav" download="aec_test_dr.wav">Download WAV</a>
          </div>
          <div class="aec-spec-row">
            <div class="aec-spec-yaxis"><span>8 kHz</span><span>4 kHz</span><span>0 kHz</span></div>
            <div class="aec-spec-main">
              <div class="aec-spec-viewport" title="Click to seek and play">
                <img src="../_static/aec_spec_dr.png" alt="Spectrogram of aec_test_dr.wav" draggable="false" />
                <div class="aec-playhead"></div>
                <div class="aec-hoverline"></div>
                <div class="aec-hover-time">0:00.0</div>
              </div>
              <div class="aec-spec-xaxis">
                <span style="left:0%">0s</span><span style="left:18.79%">10s</span><span style="left:37.58%">20s</span><span style="left:56.37%">30s</span><span style="left:75.17%">40s</span><span style="left:93.96%">50s</span>
              </div>
            </div>
          </div>
          <audio class="aec-card-audio" controls preload="none" src="../_static/aec_test_dr.wav"></audio>
        </div>

        <div class="aec-audio-card" data-duration="53.184">
          <div class="aec-card-header">
            <div><span class="aec-card-title">AECNET1</span><span class="aec-card-desc">DR AEC + neural mask AEC output (<code>aec_aecnet1.wav</code>)</span></div>
            <a class="aec-card-dl" href="../_static/aec_aecnet1.wav" download="aec_aecnet1.wav">Download WAV</a>
          </div>
          <div class="aec-spec-row">
            <div class="aec-spec-yaxis"><span>8 kHz</span><span>4 kHz</span><span>0 kHz</span></div>
            <div class="aec-spec-main">
              <div class="aec-spec-viewport" title="Click to seek and play">
                <img src="../_static/aec_spec_aecnet1.png" alt="Spectrogram of aec_aecnet1.wav" draggable="false" />
                <div class="aec-playhead"></div>
                <div class="aec-hoverline"></div>
                <div class="aec-hover-time">0:00.0</div>
              </div>
              <div class="aec-spec-xaxis">
                <span style="left:0%">0s</span><span style="left:18.80%">10s</span><span style="left:37.61%">20s</span><span style="left:56.41%">30s</span><span style="left:75.21%">40s</span><span style="left:94.01%">50s</span>
              </div>
            </div>
          </div>
          <audio class="aec-card-audio" controls preload="none" src="../_static/aec_aecnet1.wav"></audio>
        </div>
      </div>

      <script>
      (function () {
        var root = document.getElementById("aec-demo-list");
        if (!root) return;
        var cards = Array.prototype.slice.call(root.querySelectorAll(".aec-audio-card"));
        var audios = cards.map(function (c) { return c.querySelector("audio"); });

        function fmtTime(sec) {
          var m = Math.floor(sec / 60);
          var s = sec - m * 60;
          return m + ":" + (s < 10 ? "0" : "") + s.toFixed(1);
        }

        cards.forEach(function (card) {
          var audio = card.querySelector("audio");
          var viewport = card.querySelector(".aec-spec-viewport");
          var playhead = card.querySelector(".aec-playhead");
          var hoverline = card.querySelector(".aec-hoverline");
          var hoverTime = card.querySelector(".aec-hover-time");
          var fallbackDur = parseFloat(card.getAttribute("data-duration")) || 0;
          var pendingRatio = null;
          var rafId = null;

          function getDur() {
            return (Number.isFinite(audio.duration) && audio.duration > 0) ? audio.duration : fallbackDur;
          }

          function syncPlayhead() {
            var dur = getDur();
            if (dur > 0) {
              var pct = Math.max(0, Math.min(100, (audio.currentTime / dur) * 100));
              playhead.style.left = pct.toFixed(3) + "%";
              playhead.classList.add("is-active");
            }
          }

          function tick() {
            syncPlayhead();
            if (!audio.paused && !audio.ended) {
              rafId = window.requestAnimationFrame(tick);
            } else {
              rafId = null;
            }
          }

          audio.addEventListener("play", function () {
            audios.forEach(function (other) {
              if (other !== audio && !other.paused) {
                other.pause();
              }
            });
            if (!rafId) rafId = window.requestAnimationFrame(tick);
          });

          audio.addEventListener("pause", function () {
            if (rafId) {
              window.cancelAnimationFrame(rafId);
              rafId = null;
            }
            syncPlayhead();
          });

          audio.addEventListener("timeupdate", syncPlayhead);
          audio.addEventListener("seeked", syncPlayhead);
          audio.addEventListener("ended", function () {
            if (rafId) {
              window.cancelAnimationFrame(rafId);
              rafId = null;
            }
            syncPlayhead();
          });

          audio.addEventListener("loadedmetadata", function () {
            if (pendingRatio !== null && Number.isFinite(audio.duration) && audio.duration > 0) {
              audio.currentTime = pendingRatio * audio.duration;
              pendingRatio = null;
              syncPlayhead();
              audio.play().catch(function () {});
            }
          });

          viewport.addEventListener("mousemove", function (e) {
            var rect = viewport.getBoundingClientRect();
            if (rect.width <= 0) return;
            var ratio = Math.max(0, Math.min(1, (e.clientX - rect.left) / rect.width));
            var pct = ratio * 100;
            hoverline.style.left = pct.toFixed(3) + "%";
            hoverTime.style.left = Math.max(5, Math.min(95, pct)).toFixed(3) + "%";
            hoverTime.textContent = fmtTime(ratio * getDur());
          });

          viewport.addEventListener("click", function (e) {
            var rect = viewport.getBoundingClientRect();
            if (rect.width <= 0) return;
            var ratio = Math.max(0, Math.min(1, (e.clientX - rect.left) / rect.width));
            if (Number.isFinite(audio.duration) && audio.duration > 0) {
              audio.currentTime = ratio * audio.duration;
              syncPlayhead();
              audio.play().catch(function () {});
            } else {
              pendingRatio = ratio;
              playhead.style.left = (ratio * 100).toFixed(3) + "%";
              playhead.classList.add("is-active");
              audio.load();
            }
          });
        });
      })();
      </script>

.. only:: latex

   .. list-table::
      :header-rows: 1
      :widths: 30 70

      * - File Name
        - Description
      * - :download:`aec_in_far.wav <../../_static/aec_in_far.wav>`
        - Far-end signal (speaker playback reference signal)
      * - :download:`aec_in_near.wav <../../_static/aec_in_near.wav>`
        - Near-end signal (microphone signal containing echo)
      * - :download:`aec_test_fd.wav <../../_static/aec_test_fd.wav>`
        - FD AEC output audio
      * - :download:`aec_test_dr.wav <../../_static/aec_test_dr.wav>`
        - DR AEC output audio
      * - :download:`aec_aecnet1.wav <../../_static/aec_aecnet1.wav>`
        - AECNET1 output audio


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

**Test method:** call ``aec_create(16000, 4, mic_num, mode)``, then time ``aec_process()``. Memory is the heap taken by ``aec_create``. CPU usage is the average ``aec_process`` time divided by the frame length.

The figure compares CPU usage for the 12 configurations on one scale. The dashed line is 100% of one core. A bar to the right of that line does not finish within the frame time.

.. only:: html

   .. figure:: ../../_static/AEC_CPU_Usage_Comparison_EN.png
      :alt: CPU usage of FD, DR, and AECNET1 with 1 to 4 microphones on ESP32-P4, ESP32-S31, and ESP32-S3
      :width: 100%

      CPU usage is the average ``aec_process`` time divided by the frame length.

ESP32-S3
^^^^^^^^

ESP32-S3 v0.1.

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

ESP32-P4 v3.1.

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

ESP32-S31 v0.0.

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
